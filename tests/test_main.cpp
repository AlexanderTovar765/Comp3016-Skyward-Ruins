// This part of the code is for the unit tests for the engine-independent game logic (sr_core).
// Deliberately framework-free so no extra library needs approval.
// Run: ctest --output-on-failure   (or run sr_tests directly)


#include "game/AABB.h"
#include "game/FlyCamera.h"
#include "game/LevelGenerator.h"
#include "game/Physics.h"
#include "game/Primitives.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace {

int g_failures = 0;
int g_checks = 0;

#define CHECK(cond)                                                                  \
    do {                                                                             \
        ++g_checks;                                                                  \
        if (!(cond)) {                                                               \
            ++g_failures;                                                            \
            std::printf("  FAILED: %s  (%s:%d)\n", #cond, __FILE__, __LINE__);       \
        }                                                                            \
    } while (0)

#define CHECK_NEAR(a, b, tol) CHECK(std::abs((a) - (b)) <= (tol))

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

#define TEST(name)                                       \
    void name();                                         \
    Registrar registrar_##name(#name, name);             \
    void name()

using namespace sr;

TEST(aabb_intersection_is_strict) {
    const AABB a = AABB::fromCentre({0, 0, 0}, {1, 1, 1});
    CHECK(a.intersects(AABB::fromCentre({1.5f, 0, 0}, {1, 1, 1})));
    CHECK(!a.intersects(AABB::fromCentre({2.0f, 0, 0}, {1, 1, 1}))); // This part of the code is for the touching faces only
    CHECK(!a.intersects(AABB::fromCentre({0, 5, 0}, {1, 1, 1})));
}

TEST(horizontal_gap_measures_footprint_distance) {
    const AABB a = AABB::fromCentre({0, 0, 0}, {1, 1, 1});
    CHECK_NEAR(horizontalGap(a, AABB::fromCentre({5, 10, 0}, {1, 1, 1})), 3.0f, 1e-5f);
    CHECK_NEAR(horizontalGap(a, AABB::fromCentre({4, 0, 4}, {1, 1, 1})), std::sqrt(8.0f), 1e-5f);
    CHECK_NEAR(horizontalGap(a, AABB::fromCentre({0.5f, 0, 0}, {1, 1, 1})), 0.0f, 1e-6f);
}

TEST(transformed_aabb_encloses_rotated_box) {
    const AABB unit = AABB::fromCentre({0, 0, 0}, {1, 1, 1});
    const glm::mat4 m = glm::rotate(glm::translate(glm::mat4(1.0f), {10, 0, 0}), glm::radians(45.0f), {0, 1, 0});
    const AABB t = transformAABB(unit, m);
    CHECK_NEAR(t.centre().x, 10.0f, 1e-4f);
    CHECK_NEAR(t.halfExtents().x, std::sqrt(2.0f), 1e-4f);
    CHECK_NEAR(t.halfExtents().y, 1.0f, 1e-4f);
}

TEST(jump_reach_matches_projectile_formula) {
    const JumpPhysics p;
    CHECK_NEAR(p.apexHeight(p.jumpSpeed), 121.0f / 56.0f, 1e-4f);
    CHECK_NEAR(p.maxHorizontalReach(0.0f, p.jumpSpeed), p.runSpeed * 2.0f * p.jumpSpeed / p.gravity, 1e-4f);
    CHECK(p.maxHorizontalReach(-2.0f, p.jumpSpeed) > p.maxHorizontalReach(0.0f, p.jumpSpeed));
    CHECK(p.maxHorizontalReach(10.0f, p.jumpSpeed) == 0.0f); // This part of the code is for the too high to reach area
}

TEST(generation_is_deterministic) {
    const LevelGenerator gen{JumpPhysics{}};
    const LevelDesc a = gen.generate(42);
    const LevelDesc b = gen.generate(42);
    const LevelDesc c = gen.generate(43);
    CHECK(a.platforms.size() == b.platforms.size());
    bool same = a.crystals.size() == b.crystals.size();
    for (size_t i = 0; same && i < a.platforms.size(); ++i) {
        same = a.platforms[i].centre == b.platforms[i].centre;
    }
    CHECK(same);
    CHECK(a.platforms.back().centre != c.platforms.back().centre);
}

TEST(every_generated_jump_is_reachable) {
    const JumpPhysics phys;
    const LevelGenerator gen{phys};
    int bad = 0;
    for (uint32_t seed = 1; seed <= 500; ++seed) {
        const LevelDesc level = gen.generate(seed);
        for (size_t i = 1; i < level.platforms.size(); ++i) {
            if (!LevelGenerator::isJumpReachable(level.platforms[i - 1], level.platforms[i], phys, 0.75f)) {
                if (bad < 5) {
                    std::printf("    unreachable: seed %u, platform %zu\n", seed, i);
                }
                ++bad;
            }
        }
    }
    CHECK(bad == 0);
}

TEST(generated_platforms_do_not_overlap) {
    const LevelGenerator gen{JumpPhysics{}};
    int overlaps = 0;
    for (uint32_t seed = 1; seed <= 500; ++seed) {
        const LevelDesc level = gen.generate(seed);
        for (size_t i = 0; i < level.platforms.size(); ++i) {
            for (size_t j = i + 1; j < level.platforms.size(); ++j) {
                if (level.platforms[i].sweptBounds().intersects(level.platforms[j].sweptBounds())) {
                    ++overlaps;
                }
            }
        }
    }
    CHECK(overlaps == 0);
}

TEST(level_structure_is_valid) {
    const LevelGenerator gen{JumpPhysics{}};
    for (uint32_t seed = 1; seed <= 100; ++seed) {
        const LevelDesc level = gen.generate(seed);
        CHECK(static_cast<int>(level.platforms.size()) == gen.settings().platformCount);
        CHECK(level.platforms.front().type == PlatformType::Start);
        CHECK(level.platforms.back().type == PlatformType::Goal);
        CHECK(static_cast<int>(level.crystals.size()) >= gen.settings().minCrystals);
        for (const PlatformDesc& p : level.platforms) {
            CHECK(p.centre.y - p.halfExtents.y > level.killHeight);
        }
    }
}

TEST(cube_has_outward_normals) {
    const MeshData m = primitives::cube();
    CHECK(m.vertices.size() == 24u);
    CHECK(m.indices.size() == 36u);
    for (size_t i = 0; i < m.indices.size(); i += 3) {
        const glm::vec3 a = m.vertices[m.indices[i]].position;
        const glm::vec3 b = m.vertices[m.indices[i + 1]].position;
        const glm::vec3 c = m.vertices[m.indices[i + 2]].position;
        const glm::vec3 faceNormal = glm::cross(b - a, c - a);
        CHECK(glm::dot(faceNormal, m.vertices[m.indices[i]].normal) > 0.0f); // This part of the code is for the CCW winding
    }
}

TEST(fly_camera_moves_where_it_looks) {
    FlyCamera cam({0, 0, 0}, 0.0f, 0.0f);   // This part of the code is for the yaw 0 looks towards -Z
    cam.move({0, 0, 1}, 5.0f);
    CHECK_NEAR(cam.position().z, -5.0f, 1e-4f);
    cam.rotate(-1.5707963f, 0.0f);           // This part of the code is for the turn right by 90 degrees: now looking towards +X
    cam.move({0, 0, 1}, 2.0f);
    CHECK_NEAR(cam.position().x, 2.0f, 1e-4f);
    cam.move({0, 1, 0}, 3.0f);               // This part of the code is for the "up" is always world-vertical
    CHECK_NEAR(cam.position().y, 3.0f, 1e-4f);
    cam.rotate(0.0f, 10.0f);                 // This part of the code is for the pitch is clamped so the view never flips
    CHECK(cam.forward().y < 1.0f && cam.forward().y > 0.99f);
}

} // This part of the code is for the namespace

int main() {
    int failedTests = 0;
    for (const TestCase& t : registry()) {
        const int before = g_failures;
        t.fn();
        const bool ok = g_failures == before;
        failedTests += ok ? 0 : 1;
        std::printf("[%s] %s\n", ok ? " OK " : "FAIL", t.name);
    }
    std::printf("\n%zu tests, %d checks, %d failed tests\n", registry().size(), g_checks, failedTests);
    return failedTests == 0 ? 0 : 1;
}
