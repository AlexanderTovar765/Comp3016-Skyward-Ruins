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

bool isSpecial(PlatformType t) {
    return t != PlatformType::Start && t != PlatformType::Normal && t != PlatformType::Goal;
}

// Platforms that never move or disappear: safe places for crystals.
bool isSolidStatic(PlatformType t) {
    return t == PlatformType::Start || t == PlatformType::Normal || t == PlatformType::Goal || t == PlatformType::Ice;
}

glm::vec3 sizeFor(PlatformType type, Rng& rng) {
    switch (type) {
    case PlatformType::Goal:      return {2.5f, 0.5f, 2.5f};
    case PlatformType::Moving:    return {1.3f, 0.35f, 1.3f};
    case PlatformType::Bounce:    return {1.2f, 0.35f, 1.2f};
    case PlatformType::Crumbling: return {1.3f, 0.4f, 1.3f};
    case PlatformType::Lift:      return {1.3f, 0.35f, 1.3f};
    case PlatformType::Cloud:     return {rng.range(1.4f, 1.9f), 0.45f, rng.range(1.4f, 1.9f)};
    case PlatformType::Ice:       return {rng.range(1.5f, 2.1f), 0.4f, rng.range(1.5f, 2.1f)};
    default: return {rng.range(1.0f, 2.0f), rng.range(0.4f, 0.9f), rng.range(1.0f, 2.0f)};
    }
}

// Adds a short dead-end side path, 2 or 3 platforms long, branching sideways off the
// main path, with an extra life at its end. Every jump must work in both directions,
// because the player has to come back the same way. Gives up quietly if it doesn't fit.
void addBranch(LevelDesc& level, Rng& rng, const JumpPhysics& physics, const GeneratorSettings& s) {
    const int n = level.pathCount;
    if (n < 10) {
        return;
    }
    for (int attempt = 0; attempt < 16; ++attempt) {
        const int from = static_cast<int>(rng.range(4.0f, static_cast<float>(n - 4)));
        if (level.platforms[static_cast<size_t>(from)].type != PlatformType::Normal) {
            continue;
        }
        // Branch off at right angles to the path's direction at that point.
        glm::vec3 along = level.platforms[static_cast<size_t>(from + 1)].centre -
                          level.platforms[static_cast<size_t>(from - 1)].centre;
        along.y = 0.0f;
        along = glm::normalize(along);
        glm::vec3 dir = rng.chance(0.5f) ? glm::vec3(along.z, 0.0f, -along.x) : glm::vec3(-along.z, 0.0f, along.x);

        const int count = rng.chance(0.5f) ? 2 : 3;
        std::vector<PlatformDesc> branch;
        PlatformDesc prev = level.platforms[static_cast<size_t>(from)];
        bool ok = true;
        for (int k = 0; k < count && ok; ++k) {
            PlatformDesc c;
            c.type = PlatformType::Normal;
            c.branchFrom = from;
            c.halfExtents = {rng.range(1.0f, 1.5f), rng.range(0.4f, 0.7f), rng.range(1.0f, 1.5f)};
            const float turn = rng.range(-0.3f, 0.3f);
            dir = glm::vec3(dir.x * std::cos(turn) - dir.z * std::sin(turn), 0.0f,
                            dir.x * std::sin(turn) + dir.z * std::cos(turn));
            const float dy = rng.range(-0.4f, 0.8f);
            const float reach = std::min(physics.maxHorizontalReach(dy, physics.jumpSpeed),
                                         physics.maxHorizontalReach(-dy, physics.jumpSpeed)) * s.reachSafety;
            const float gap = rng.range(s.minGap, std::max(s.minGap, reach));
            const float dist = supportDistance(prev.halfExtents, dir) + gap + supportDistance(c.halfExtents, dir);
            c.centre = prev.centre + dir * dist;
            c.centre.y = prev.top() + dy - c.halfExtents.y;

            const bool there = LevelGenerator::isJumpReachable(prev, c, physics, s.reachSafety);
            const bool back = LevelGenerator::isJumpReachable(c, prev, physics, s.reachSafety);
            const AABB swept = c.sweptBounds().expanded({0.6f, 3.0f, 0.6f});
            const auto hits = [&](const PlatformDesc& p) { return swept.intersects(p.sweptBounds()); };
            const AABB clearance = c.bounds().expanded(glm::vec3(1.0f));
            const bool coversCrystal = std::any_of(level.crystals.begin(), level.crystals.end(),
                                                   [&](const glm::vec3& p) { return clearance.contains(p); });
            ok = there && back && !coversCrystal &&
                 std::none_of(level.platforms.begin(), level.platforms.end(), hits) &&
                 std::none_of(branch.begin(), branch.end(), hits);
            branch.push_back(c);
            prev = c;
        }
        if (ok) {
            level.platforms.insert(level.platforms.end(), branch.begin(), branch.end());
            const PlatformDesc& end = branch.back();
            level.hearts.push_back(end.centre + glm::vec3(0.0f, end.halfExtents.y + 1.0f, 0.0f));
            return;
        }
    }
}

} // This part of the code is for the namespace

int unlockLevel(PlatformType type) {
    switch (type) {
    case PlatformType::Crumbling: return 2;
    case PlatformType::Lift:      return 3;
    case PlatformType::Cloud:     return 4;
    case PlatformType::Ice:       return 5;
    default:                      return 1;
    }
}

LevelGenerator::LevelGenerator(const JumpPhysics& physics, const GeneratorSettings& settings)
    : m_physics(physics), m_settings(settings) {}

int LevelGenerator::platformCountFor(int levelNumber) const {
    const int extra = std::min((std::max(levelNumber, 1) - 1) * m_settings.extraPlatformsPerLevel,
                               m_settings.maxExtraPlatforms);
    return m_settings.platformCount + extra;
}

bool LevelGenerator::isJumpReachable(const PlatformDesc& from, const PlatformDesc& to,
                                     const JumpPhysics& physics, float safety) {
    const float launch = launchSpeedFrom(from, physics);
    // A lift goes up and down, so the player can jump off it at its highest point
    // and wait for the next one to reach its lowest.
    const float fromTop = from.top() + (from.isLift() ? from.moveAmplitude : 0.0f);
    const float toTop = to.top() - (to.isLift() ? to.moveAmplitude : 0.0f);
    const float dy = toTop - fromTop;
    if (dy > physics.apexHeight(launch) * 0.95f) {
        return false;
    }
    const float reach = physics.maxHorizontalReach(dy, launch) * safety;
    return horizontalGap(from.bounds(), to.bounds()) <= reach + 1e-3f;
}

LevelDesc LevelGenerator::generate(uint32_t seed, int levelNumber) const {
    const GeneratorSettings& s = m_settings;
    Rng rng(seed);

    LevelDesc level;
    level.seed = seed;
    level.levelNumber = std::max(levelNumber, 1);
    const int platformCount = platformCountFor(level.levelNumber);

    // The special platform types this level may use, in the order they are tried.
    struct Special { PlatformType type; float chance; };
    std::vector<Special> specials;
    for (const Special& sp : {Special{PlatformType::Bounce, s.bounceChance}, Special{PlatformType::Moving, s.movingChance},
                              Special{PlatformType::Crumbling, s.crumblingChance}, Special{PlatformType::Lift, s.liftChance},
                              Special{PlatformType::Cloud, s.cloudChance}, Special{PlatformType::Ice, s.iceChance}}) {
        if (unlockLevel(sp.type) <= level.levelNumber) {
            specials.push_back(sp);
        }
    }
    // A type introduced on this level must appear at least once, so the player meets it.
    PlatformType introduced = PlatformType::Normal;
    for (const Special& sp : specials) {
        if (unlockLevel(sp.type) == level.levelNumber && unlockLevel(sp.type) > 1) {
            introduced = sp.type;
        }
    }
    bool introPlaced = introduced == PlatformType::Normal;

    PlatformDesc start;
    start.type = PlatformType::Start;
    start.halfExtents = {3.0f, 0.5f, 3.0f};
    start.centre = {0.0f, -0.5f, 0.0f};
    level.platforms.push_back(start);
    level.spawn = {0.0f, start.top(), 0.0f};

    float heading = 0.0f; // This part of the code is for the 0 = straight ahead along -Z

    for (int i = 1; i < platformCount; ++i) {
        const PlatformDesc prev = level.platforms.back(); // This part of the code is for the copy: push_back may reallocate
        const bool isLast = (i == platformCount - 1);

        PlatformDesc candidate;
        float candidateHeading = heading;
        bool placed = false;

        for (int attempt = 0; attempt < 16 && !placed; ++attempt) {
            candidate = PlatformDesc{};

            // This part of the code is for the choose the platform type. Keep the opening gentle and never chain specials.
            const bool prevSpecial = isSpecial(prev.type);
            candidate.type = PlatformType::Normal;
            if (isLast) {
                candidate.type = PlatformType::Goal;
            } else if (i >= 3 && !prevSpecial) {
                if (!introPlaced && attempt < 12) {
                    candidate.type = introduced; // first chance to show the new type
                } else {
                    for (const Special& sp : specials) {
                        if (rng.chance(sp.chance)) {
                            candidate.type = sp.type;
                            break;
                        }
                    }
                }
            }
            candidate.halfExtents = sizeFor(candidate.type, rng);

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
            } else if (candidate.type == PlatformType::Lift) {
                candidate.moveAxis = glm::vec3(0.0f, 1.0f, 0.0f); // straight up and down
                candidate.moveAmplitude = rng.range(1.0f, 1.6f);
                candidate.moveSpeed = rng.range(0.6f, 1.0f);
                candidate.movePhase = rng.range(0.0f, 6.2831853f);
            } else if (candidate.type == PlatformType::Cloud) {
                candidate.cycleOffset = rng.range(0.0f, 5.0f);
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
        if (candidate.type == introduced) {
            introPlaced = true;
        }

        // This part of the code is for the crystals: on top of some static platforms, and floating over some gaps.
        const bool staticPlatform = candidate.type == PlatformType::Normal;
        if (staticPlatform && rng.chance(s.crystalChance)) {
            level.crystals.push_back(candidate.centre + glm::vec3(0.0f, candidate.halfExtents.y + 1.0f, 0.0f));
        }
        const float dy = candidate.top() - prev.top();
        const bool staticPair = isSolidStatic(prev.type) && isSolidStatic(candidate.type);
        if (staticPair && dy < 0.5f && rng.chance(s.arcCrystalChance)) {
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

    level.pathCount = static_cast<int>(level.platforms.size());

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

    // Now and then, a bonus side path leading to an extra life.
    if (rng.chance(s.branchChance)) {
        addBranch(level, rng, m_physics, s);
    }

    float lowest = 0.0f;
    for (const PlatformDesc& p : level.platforms) {
        lowest = std::min(lowest, p.centre.y - p.halfExtents.y - (p.isLift() ? p.moveAmplitude : 0.0f));
    }
    level.killHeight = lowest - 12.0f;
    return level;
}

} // This part of the code is for the namespace sr
