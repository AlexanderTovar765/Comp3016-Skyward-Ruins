#include "game/LevelGenerator.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace sr {

namespace {

class Rng {
public:
    explicit Rng(uint32_t seed) : m_engine(seed) {}
    float range(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(m_engine); }
    bool chance(float p) { return range(0.0f, 1.0f) < p; }

private:
    std::mt19937 m_engine;
};

// This part of the code is for the distance from a box's centre to its edge along a horizontal direction.
float supportDistance(const glm::vec3& halfExtents, const glm::vec3& dir) {
    return std::abs(dir.x) * halfExtents.x + std::abs(dir.z) * halfExtents.z;
}

float launchSpeedFrom(const PlatformDesc& p, const JumpPhysics& physics) {
    return p.type == PlatformType::Bounce ? physics.bounceSpeed : physics.jumpSpeed;
}

} // This part of the code is for the namespace

LevelGenerator::LevelGenerator(const JumpPhysics& physics, const GeneratorSettings& settings)
    : m_physics(physics), m_settings(settings) {}

bool LevelGenerator::isJumpReachable(const PlatformDesc& from, const PlatformDesc& to,
                                     const JumpPhysics& physics, float safety) {
    const float launch = launchSpeedFrom(from, physics);
    const float dy = to.top() - from.top();
    if (dy > physics.apexHeight(launch) * 0.95f) {
        return false;
    }
    const float reach = physics.maxHorizontalReach(dy, launch) * safety;
    return horizontalGap(from.bounds(), to.bounds()) <= reach + 1e-3f;
}

LevelDesc LevelGenerator::generate(uint32_t seed) const {
    const GeneratorSettings& s = m_settings;
    Rng rng(seed);

    LevelDesc level;
    level.seed = seed;

    PlatformDesc start;
    start.type = PlatformType::Start;
    start.halfExtents = {3.0f, 0.5f, 3.0f};
    start.centre = {0.0f, -0.5f, 0.0f};
    level.platforms.push_back(start);
    level.spawn = {0.0f, start.top(), 0.0f};

    float heading = 0.0f; // This part of the code is for the 0 = straight ahead along -Z

    for (int i = 1; i < s.platformCount; ++i) {
        const PlatformDesc prev = level.platforms.back(); // This part of the code is for the copy: push_back may reallocate
        const bool isLast = (i == s.platformCount - 1);

        PlatformDesc candidate;
        float candidateHeading = heading;
        bool placed = false;

        for (int attempt = 0; attempt < 16 && !placed; ++attempt) {
            candidate = PlatformDesc{};

            // This part of the code is for the choose the platform type. Keep the opening gentle and never chain specials.
            const bool prevSpecial = prev.type == PlatformType::Moving || prev.type == PlatformType::Bounce;
            if (isLast) {
                candidate.type = PlatformType::Goal;
            } else if (i >= 3 && !prevSpecial && rng.chance(s.bounceChance)) {
                candidate.type = PlatformType::Bounce;
            } else if (i >= 3 && !prevSpecial && rng.chance(s.movingChance)) {
                candidate.type = PlatformType::Moving;
            } else {
                candidate.type = PlatformType::Normal;
            }

            switch (candidate.type) {
            case PlatformType::Goal:   candidate.halfExtents = {2.5f, 0.5f, 2.5f}; break;
            case PlatformType::Moving: candidate.halfExtents = {1.3f, 0.35f, 1.3f}; break;
            case PlatformType::Bounce: candidate.halfExtents = {1.2f, 0.35f, 1.2f}; break;
            default: candidate.halfExtents = {rng.range(1.0f, 2.0f), rng.range(0.4f, 0.9f), rng.range(1.0f, 2.0f)}; break;
            }

            // This part of the code is for the direction: a bounded random walk that keeps heading roughly forward.
            candidateHeading = std::clamp(heading + rng.range(-s.maxTurn, s.maxTurn), -s.maxHeading, s.maxHeading);
            const glm::vec3 dir(std::sin(candidateHeading), 0.0f, -std::cos(candidateHeading));

            // This part of the code is for the height change and gap sized from the real jump arc.
            const float launch = launchSpeedFrom(prev, m_physics);
            const float maxRise = prev.type == PlatformType::Bounce ? s.bounceRise : s.maxRise;
            const float dy = rng.range(-s.maxDrop, maxRise);
            const float reach = m_physics.maxHorizontalReach(dy, launch) * s.reachSafety;
            const float gap = rng.range(s.minGap, std::max(s.minGap, reach));

            const float along = supportDistance(prev.halfExtents, dir) + gap + supportDistance(candidate.halfExtents, dir);
            candidate.centre = prev.centre + dir * along;
            candidate.centre.y = prev.top() + dy - candidate.halfExtents.y;

            if (candidate.type == PlatformType::Moving) {
                candidate.moveAxis = glm::vec3(dir.z, 0.0f, -dir.x); // This part of the code is for having sideways to the path
                candidate.moveAmplitude = rng.range(1.0f, 2.0f);
                candidate.moveSpeed = rng.range(0.7f, 1.2f);
                candidate.movePhase = rng.range(0.0f, 6.2831853f);
            }

            // This part of the code is for validate: jumpable, and not overlapping any earlier platform (with headroom).
            if (!isJumpReachable(prev, candidate, m_physics, s.reachSafety)) {
                continue;
            }
            const AABB swept = candidate.sweptBounds().expanded({0.6f, 3.0f, 0.6f});
            placed = std::none_of(level.platforms.begin(), level.platforms.end(),
                                  [&](const PlatformDesc& p) { return swept.intersects(p.sweptBounds()); });
        }

        if (!placed) {
            // This part of the code is for the fallback that is always valid: a level, ordinary platform straight ahead.
            candidateHeading = heading;
            const glm::vec3 dir(std::sin(heading), 0.0f, -std::cos(heading));
            candidate = PlatformDesc{};
            candidate.type = isLast ? PlatformType::Goal : PlatformType::Normal;
            candidate.halfExtents = isLast ? glm::vec3(2.5f, 0.5f, 2.5f) : glm::vec3(1.5f, 0.5f, 1.5f);
            const float along = supportDistance(prev.halfExtents, dir) + s.minGap + supportDistance(candidate.halfExtents, dir);
            candidate.centre = prev.centre + dir * along;
            candidate.centre.y = prev.top() - candidate.halfExtents.y;
        }

        heading = candidateHeading;
        level.platforms.push_back(candidate);

        // This part of the code is for the crystals: on top of some static platforms, and floating over some gaps.
        const bool staticPlatform = candidate.type == PlatformType::Normal;
        if (staticPlatform && rng.chance(s.crystalChance)) {
            level.crystals.push_back(candidate.centre + glm::vec3(0.0f, candidate.halfExtents.y + 1.0f, 0.0f));
        }
        const float dy = candidate.top() - prev.top();
        const bool staticPair = prev.type != PlatformType::Moving && candidate.type != PlatformType::Moving;
        if (staticPair && dy < 0.5f && prev.type != PlatformType::Bounce && rng.chance(s.arcCrystalChance)) {
            // This part of the code is for the midway between the two facing edges, at a height a normal jump passes through.
            const AABB a = prev.bounds();
            const AABB b = candidate.bounds();
            glm::vec3 pa = glm::clamp(b.centre(), a.min, a.max);
            glm::vec3 pb = glm::clamp(a.centre(), b.min, b.max);
            glm::vec3 mid = (pa + pb) * 0.5f;
            mid.y = std::max(prev.top(), candidate.top()) + 1.3f;
            level.crystals.push_back(mid);
        }
    }

    // This part of the code is for the guarantee a minimum number of crystals by topping up static platforms.
    for (size_t i = 1; i + 1 < level.platforms.size() &&
                       static_cast<int>(level.crystals.size()) < s.minCrystals; ++i) {
        const PlatformDesc& p = level.platforms[i];
        if (p.type != PlatformType::Normal) {
            continue;
        }
        const glm::vec3 pos = p.centre + glm::vec3(0.0f, p.halfExtents.y + 1.0f, 0.0f);
        const bool taken = std::any_of(level.crystals.begin(), level.crystals.end(),
                                       [&](const glm::vec3& c) { return glm::length(c - pos) < 0.5f; });
        if (!taken) {
            level.crystals.push_back(pos);
        }
    }

    float lowest = 0.0f;
    for (const PlatformDesc& p : level.platforms) {
        lowest = std::min(lowest, p.centre.y - p.halfExtents.y);
    }
    level.killHeight = lowest - 12.0f;
    return level;
}

} // This part of the code is for the namespace sr
