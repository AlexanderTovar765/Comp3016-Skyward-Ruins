// This part of the code is for the unit tests for the engine-independent game logic (sr_core).
// Deliberately framework-free so no extra library needs approval.
// Run: ctest --output-on-failure   (or run sr_tests directly)


#include "game/AABB.h"
#include "game/FlyCamera.h"
#include "game/Frustum.h"
#include "game/Level.h"
#include "game/LevelGenerator.h"
#include "game/OrbitCamera.h"
#include "game/Physics.h"
#include "game/Player.h"
#include "game/Primitives.h"
#include "util/Noise.h"
#include "util/PixelFont.h"
#include "util/ProceduralTextures.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <algorithm>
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

TEST(falling_box_lands_exactly_on_platform) {
    const std::vector<AABB> world = {AABB::fromCentre({0, -0.5f, 0}, {5, 0.5f, 5})};
    glm::vec3 centre(0, 3, 0);
    glm::vec3 vel(0, -10, 0);
    const glm::vec3 half(0.35f, 0.7f, 0.35f);
    const CollisionResult r = moveAndCollide(centre, half, vel, {0, -5, 0}, world);
    CHECK(r.grounded);
    CHECK(r.groundIndex == 0);
    CHECK_NEAR(centre.y, 0.7f, 1e-3f);
    CHECK_NEAR(vel.y, 0.0f, 1e-6f);
}

TEST(wall_blocks_horizontal_movement) {
    const std::vector<AABB> world = {AABB::fromCentre({3, 0, 0}, {1, 5, 5})};
    glm::vec3 centre(0, 0, 0);
    glm::vec3 vel(10, 0, 0);
    const glm::vec3 half(0.5f);
    const CollisionResult r = moveAndCollide(centre, half, vel, {5, 0, 0}, world);
    CHECK(r.hitWall);
    CHECK(!r.grounded);
    CHECK_NEAR(centre.x, 1.5f, 1e-3f);
    CHECK_NEAR(vel.x, 0.0f, 1e-6f);
}

TEST(penetration_is_resolved_along_shallowest_axis) {
    const std::vector<AABB> world = {AABB::fromCentre({0, 0, 0}, {1, 1, 1})};
    glm::vec3 centre(1.3f, 0.2f, 0.0f); // overlaps by 0.2 on X (half 0.5)
    resolvePenetration(centre, glm::vec3(0.5f), world);
    CHECK(centre.x >= 1.5f);
    CHECK_NEAR(centre.y, 0.2f, 1e-6f);
}

// ---------------------------------------------------------------- Player

std::vector<AABB> flatGround() { return {AABB::fromCentre({0, -0.5f, 0}, {50, 0.5f, 50})}; }

void settle(Player& player, const std::vector<AABB>& world, int steps = 30) {
    const std::vector<glm::vec3> deltas(world.size(), glm::vec3(0.0f));
    for (int i = 0; i < steps; ++i) {
        player.update(1.0f / 120.0f, PlayerInput{}, world, deltas);
    }
}

TEST(player_settles_on_ground) {
    const JumpPhysics phys;
    Player player(phys);
    const auto world = flatGround();
    player.reset({0, 0, 0});
    settle(player, world);
    CHECK(player.isGrounded());
    CHECK_NEAR(player.feet().y, 0.0f, 1e-3f);
}

TEST(player_jump_reaches_predicted_apex) {
    const JumpPhysics phys;
    Player player(phys);
    const auto world = flatGround();
    const std::vector<glm::vec3> deltas(1, glm::vec3(0.0f));
    player.reset({0, 0, 0});
    settle(player, world);

    PlayerInput in;
    in.jumpPressed = true;
    in.jumpHeld = true;
    float maxFeet = 0.0f;
    bool landed = false;
    for (int i = 0; i < 240 && !landed; ++i) {
        const PlayerEvents ev = player.update(1.0f / 120.0f, in, world, deltas);
        in.jumpPressed = false;
        maxFeet = std::max(maxFeet, player.feet().y);
        landed = ev.landed;
    }
    CHECK(landed);
    CHECK_NEAR(maxFeet, phys.apexHeight(phys.jumpSpeed), 0.1f);
}

TEST(releasing_jump_early_gives_lower_hop) {
    const JumpPhysics phys;
    Player player(phys);
    const auto world = flatGround();
    const std::vector<glm::vec3> deltas(1, glm::vec3(0.0f));
    player.reset({0, 0, 0});
    settle(player, world);

    PlayerInput in;
    in.jumpPressed = true;
    in.jumpHeld = true;
    float maxFeet = 0.0f;
    for (int i = 0; i < 240; ++i) {
        player.update(1.0f / 120.0f, in, world, deltas);
        in.jumpPressed = false;
        in.jumpHeld = i < 5; // let go almost immediately
        maxFeet = std::max(maxFeet, player.feet().y);
    }
    CHECK(maxFeet < phys.apexHeight(phys.jumpSpeed) * 0.6f);
}

TEST(coyote_time_allows_late_jump) {
    const JumpPhysics phys;
    Player player(phys);
    // Narrow ledge; walk off the +X edge, then press jump shortly after.
    const std::vector<AABB> world = {AABB::fromCentre({0, -0.5f, 0}, {1, 0.5f, 1})};
    const std::vector<glm::vec3> deltas(1, glm::vec3(0.0f));
    player.reset({0.0f, 0, 0});
    settle(player, world);

    PlayerInput walk;
    walk.move = {1.0f, 0.0f}; // strafe right = +X when yaw is 0
    int stepsSinceLeft = -1;
    bool jumped = false;
    for (int i = 0; i < 240 && !jumped; ++i) {
        PlayerInput in = walk;
        if (stepsSinceLeft >= 0) {
            ++stepsSinceLeft;
        }
        if (!player.isGrounded() && stepsSinceLeft < 0) {
            stepsSinceLeft = 0;
        }
        if (stepsSinceLeft == 6) { // 50 ms after leaving the ledge
            in.jumpPressed = in.jumpHeld = true;
        }
        jumped = player.update(1.0f / 120.0f, in, world, deltas).jumped;
    }
    CHECK(jumped);
}

TEST(player_rides_moving_platform) {
    const JumpPhysics phys;
    Player player(phys);
    std::vector<AABB> world = {AABB::fromCentre({0, -0.5f, 0}, {2, 0.5f, 2})};
    std::vector<glm::vec3> deltas(1, glm::vec3(0.0f));
    player.reset({0, 0, 0});
    settle(player, world);

    const float startX = player.centre().x;
    deltas[0] = {0.01f, 0.0f, 0.0f};
    for (int i = 0; i < 50; ++i) {
        world[0] = AABB::fromCentre(world[0].centre() + deltas[0], world[0].halfExtents());
        player.update(1.0f / 120.0f, PlayerInput{}, world, deltas);
    }
    CHECK_NEAR(player.centre().x - startX, 0.5f, 0.02f);
    CHECK(player.isGrounded());
}

TEST(orbit_camera_sits_behind_target_and_clamps) {
    OrbitCamera cam;
    cam.snapTo({0, 0, 0});
    CHECK(cam.position().z > 0.0f);        // yaw 0: behind the target, looking towards -Z
    CHECK(cam.position().y > 0.0f);        // default pitch looks slightly down
    cam.addInput(0.0f, 10.0f, 100.0f);     // extreme pitch and zoom are clamped
    CHECK(cam.pitch() <= OrbitCamera::kMaxPitch);
    CHECK(cam.distance() <= OrbitCamera::kMaxDistance);
}

// ---------------------------------------------------------------- Milestone 2.5: moving platforms, bounce pads

// Finds the first moving platform in the first seed that has one.
bool findMovingPlatform(const LevelGenerator& gen, LevelDesc& out, size_t& index) {
    for (uint32_t seed = 1; seed < 200; ++seed) {
        out = gen.generate(seed);
        for (size_t i = 0; i < out.platforms.size(); ++i) {
            if (out.platforms[i].type == PlatformType::Moving) {
                index = i;
                return true;
            }
        }
    }
    return false;
}

TEST(moving_platform_deltas_match_motion) {
    const LevelGenerator gen{JumpPhysics{}};
    LevelDesc desc;
    size_t moving = 0;
    CHECK(findMovingPlatform(gen, desc, moving));
    Level level(desc);
    const glm::vec3 before = level.colliders()[moving].centre();
    level.update(0.05f);
    const glm::vec3 after = level.colliders()[moving].centre();
    CHECK(glm::length(after - before) > 0.0f);
    CHECK(glm::length((after - before) - level.colliderDeltas()[moving]) < 1e-5f);
}

TEST(static_platforms_never_move) {
    const LevelGenerator gen{JumpPhysics{}};
    Level level(gen.generate(7));
    for (int i = 0; i < 600; ++i) {
        level.update(1.0f / 120.0f);
    }
    for (size_t i = 0; i < level.desc().platforms.size(); ++i) {
        if (level.desc().platforms[i].type != PlatformType::Moving) {
            CHECK(glm::length(level.colliders()[i].centre() - level.desc().platforms[i].centre) < 1e-5f);
            CHECK(glm::length(level.colliderDeltas()[i]) == 0.0f);
        }
    }
}

TEST(player_stays_on_generated_moving_platform) {
    const JumpPhysics phys;
    const LevelGenerator gen{phys};
    LevelDesc desc;
    size_t moving = 0;
    CHECK(findMovingPlatform(gen, desc, moving));
    Level level(desc);
    Player player(phys);
    player.reset({desc.platforms[moving].centre.x, desc.platforms[moving].top(), desc.platforms[moving].centre.z});

    // Stand still for 5 seconds while the platform swings back and forth.
    int groundedOnIt = 0;
    for (int i = 0; i < 600; ++i) {
        level.update(1.0f / 120.0f);
        player.update(1.0f / 120.0f, PlayerInput{}, level.colliders(), level.colliderDeltas());
        groundedOnIt += (player.isGrounded() && player.groundIndex() == static_cast<int>(moving)) ? 1 : 0;
    }
    CHECK(groundedOnIt > 590); // carried the whole time, never slid off
    CHECK(player.centre().y > desc.killHeight);
}

TEST(bounce_launch_reaches_bounce_apex) {
    const JumpPhysics phys;
    Player player(phys);
    const std::vector<AABB> world = {AABB::fromCentre({0, -0.5f, 0}, {50, 0.5f, 50})};
    const std::vector<glm::vec3> deltas(1, glm::vec3(0.0f));
    player.reset({0, 0, 0});
    for (int i = 0; i < 30; ++i) {
        player.update(1.0f / 120.0f, PlayerInput{}, world, deltas);
    }
    player.launch(phys.bounceSpeed);
    float maxFeet = 0.0f;
    for (int i = 0; i < 400; ++i) {
        player.update(1.0f / 120.0f, PlayerInput{}, world, deltas); // jump NOT held: a launch can't be cut short
        maxFeet = std::max(maxFeet, player.feet().y);
    }
    CHECK_NEAR(maxFeet, phys.apexHeight(phys.bounceSpeed), 0.15f);
    CHECK(maxFeet > phys.apexHeight(phys.jumpSpeed) * 2.0f);
}

// ---------------------------------------------------------------- Milestone 3: crystals, portal

TEST(crystals_are_collected_once) {
    LevelDesc desc;
    desc.platforms.push_back({});
    desc.crystals = {{0, 1, 0}, {10, 1, 0}};
    Level level(desc);
    CHECK(level.collectNear({0, 1.5f, 0}, 1.0f) == 1);
    CHECK(level.collectNear({0, 1.5f, 0}, 1.0f) == 0); // already collected
    CHECK(level.collectedCount() == 1);
    CHECK(level.collectNear({10, 1, 0}, 1.0f) == 1);
    CHECK(level.collectedCount() == 2);
}

TEST(portal_opens_only_when_every_crystal_is_collected) {
    const LevelGenerator gen{JumpPhysics{}};
    Level level(gen.generate(5));
    CHECK(!level.portalOpen());
    const auto crystals = level.crystals(); // copy: collecting changes the originals
    for (size_t i = 0; i < crystals.size(); ++i) {
        CHECK(!level.portalOpen());
        level.collectNear(crystals[i].position, 0.01f);
    }
    CHECK(level.portalOpen());
}

TEST(portal_stands_on_the_goal_platform) {
    const LevelGenerator gen{JumpPhysics{}};
    for (uint32_t seed = 1; seed <= 50; ++seed) {
        Level level(gen.generate(seed));
        const PlatformDesc& goal = level.desc().platforms.back();
        const glm::vec3 portal = level.portalPosition();
        CHECK(goal.bounds().expanded({0, 0, 0}).contains({portal.x, goal.centre.y, portal.z}));
        CHECK(portal.y > goal.top());
    }
}

TEST(every_crystal_can_be_reached) {
    // A crystal counts as reachable if it is close (sideways) to some platform and
    // no higher above it than the player's centre can get during a jump + pickup radius.
    const JumpPhysics phys;
    const LevelGenerator gen{phys};
    const float playerCentreHeight = 0.7f;   // Player half-height
    const float pickupRadius = 1.1f;         // App::kCrystalPickupRadius
    const float maxAbove = phys.apexHeight(phys.jumpSpeed) + playerCentreHeight + pickupRadius;
    int unreachable = 0;
    for (uint32_t seed = 1; seed <= 300; ++seed) {
        const LevelDesc level = gen.generate(seed);
        for (const glm::vec3& c : level.crystals) {
            bool ok = false;
            for (const PlatformDesc& p : level.platforms) {
                const AABB point{c, c};
                const float above = c.y - p.top();
                if (p.type != PlatformType::Moving && horizontalGap(p.bounds(), point) <= 3.0f &&
                    above >= 0.0f && above <= maxAbove) {
                    ok = true;
                    break;
                }
            }
            unreachable += ok ? 0 : 1;
        }
    }
    CHECK(unreachable == 0);
}

// ---------------------------------------------------------------- Menus: pixel font

TEST(pixel_font_glyphs_are_well_formed) {
    const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:-+/!?()<>'*";
    for (char c : chars) {
        const char* const* rows = pixelfont::glyph(c);
        CHECK(rows != nullptr);
        if (!rows) continue;
        int lit = 0;
        for (int r = 0; r < pixelfont::kGlyphHeight; ++r) {
            CHECK(std::string(rows[r]).size() == static_cast<size_t>(pixelfont::kGlyphWidth));
            for (int x = 0; x < pixelfont::kGlyphWidth; ++x) {
                CHECK(rows[r][x] == '#' || rows[r][x] == ' ');
                lit += rows[r][x] == '#' ? 1 : 0;
            }
        }
        CHECK(lit > 0); // every glyph draws something
    }
    CHECK(pixelfont::glyph('a') == pixelfont::glyph('A')); // lower case uses the capitals
    CHECK(pixelfont::glyph(' ') == nullptr);
    CHECK(pixelfont::textWidth("") == 0);
    CHECK(pixelfont::textWidth("AB") == 2 * pixelfont::kAdvance - 1);
}

// ---------------------------------------------------------------- Milestone 4: noise, terrain, textures

TEST(noise_is_deterministic_bounded_and_smooth) {
    const PerlinNoise a(7), b(7), c(8);
    float maxStep = 0.0f;
    bool differs = false;
    for (int i = 0; i < 2000; ++i) {
        const float x = i * 0.037f - 20.0f;
        const float y = i * 0.051f + 3.0f;
        const float v = a.noise(x, y);
        CHECK(v >= -1.0f && v <= 1.0f);
        CHECK(v == b.noise(x, y));
        differs = differs || v != c.noise(x, y);
        maxStep = std::max(maxStep, std::abs(a.noise(x + 0.001f, y) - v));
    }
    CHECK(differs);
    CHECK(maxStep < 0.01f); // continuous: tiny input change => tiny output change
}

TEST(terrain_mesh_has_expected_topology) {
    const PerlinNoise noise(3);
    const MeshData m = primitives::terrain(noise, 16, 100.0f, 10.0f);
    CHECK(m.vertices.size() == 17u * 17u);
    CHECK(m.indices.size() == 16u * 16u * 6u);
    bool unitNormals = true;
    for (const Vertex& v : m.vertices) {
        unitNormals = unitNormals && std::abs(glm::length(v.normal) - 1.0f) < 1e-3f;
    }
    CHECK(unitNormals);
}

TEST(procedural_textures_tile_seamlessly) {
    const ImageRGBA img = makeDetailTexture(64, 5);
    CHECK(img.pixels.size() == 64u * 64u * 4u);
    // Left and right columns should be close (they meet when the texture repeats).
    int maxDiff = 0;
    for (int y = 0; y < 64; ++y) {
        const int l = img.pixels[(y * 64 + 0) * 4];
        const int r = img.pixels[(y * 64 + 63) * 4];
        maxDiff = std::max(maxDiff, std::abs(l - r));
    }
    CHECK(maxDiff < 40);
}

TEST(plane_faces_up_with_counter_clockwise_triangles) {
    const MeshData m = primitives::plane(10.0f, 4);
    CHECK(m.vertices.size() == 25u);
    CHECK(m.indices.size() == 4u * 4u * 6u);
    for (size_t i = 0; i < m.indices.size(); i += 3) {
        const glm::vec3 a = m.vertices[m.indices[i]].position;
        const glm::vec3 b = m.vertices[m.indices[i + 1]].position;
        const glm::vec3 c = m.vertices[m.indices[i + 2]].position;
        CHECK(glm::cross(b - a, c - a).y > 0.0f); // seen from above, so back-face culling keeps it
    }
}

TEST(stone_texture_has_visible_block_pattern) {
    const ImageRGBA img = makeStoneTexture(128, 11);
    CHECK(img.width == 128 && img.height == 128);
    int darkest = 255, brightest = 0;
    for (size_t i = 0; i < img.pixels.size(); i += 4) {
        darkest = std::min(darkest, static_cast<int>(img.pixels[i]));
        brightest = std::max(brightest, static_cast<int>(img.pixels[i]));
        CHECK(img.pixels[i + 3] == 255); // fully opaque
    }
    CHECK(brightest - darkest > 60); // mortar lines are clearly darker than the stones
}

// ---------------------------------------------------------------- Milestone 5: frustum culling

TEST(frustum_culls_boxes_outside_view) {
    OrbitCamera cam;
    cam.snapTo({0, 0, 0}); // camera behind origin, looking towards -Z
    const Frustum f(cam.projection(16.0f / 9.0f) * cam.view());
    CHECK(f.intersects(AABB::fromCentre({0, 0, -10}, {1, 1, 1})));   // in front
    CHECK(!f.intersects(AABB::fromCentre({0, 0, 40}, {1, 1, 1})));   // behind camera
    CHECK(!f.intersects(AABB::fromCentre({200, 0, -10}, {1, 1, 1}))); // far to the side
    CHECK(!f.intersects(AABB::fromCentre({0, 0, -5000}, {1, 1, 1}))); // beyond far plane
}

TEST(frustum_keeps_boxes_that_straddle_an_edge) {
    OrbitCamera cam;
    cam.snapTo({0, 0, 0});
    const Frustum f(cam.projection(16.0f / 9.0f) * cam.view());
    // A long platform reaching from off-screen into view must not be culled.
    CHECK(f.intersects(AABB{{-300.0f, -1.0f, -12.0f}, {0.0f, 1.0f, -8.0f}}));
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
