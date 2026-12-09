#pragma once
#include "game/AABB.h"
#include "game/Physics.h"

#include <cstdint>
#include <vector>

namespace sr {

// Start, Normal, Moving, Bounce and Goal exist from level 1. The rest were added after
// playtest round 1 and are introduced one per level as the player progresses
// (see unlockLevel): Crumbling (2), Lift (3), Cloud (4), Ice (5).
enum class PlatformType { Start, Normal, Moving, Bounce, Goal, Crumbling, Lift, Cloud, Ice };

// The first level on which a platform type can appear.
int unlockLevel(PlatformType type);

struct PlatformDesc {
    glm::vec3 centre{0.0f};      // This part of the code is for the resting / mid-point position
    glm::vec3 halfExtents{1.0f};
    PlatformType type = PlatformType::Normal;

    // This part of the code is for the moving platforms oscillate: centre + moveAxis * amplitude * sin(speed * t + phase)
    glm::vec3 moveAxis{0.0f};
    float moveAmplitude = 0.0f;
    float moveSpeed = 0.0f;
    float movePhase = 0.0f;

    // Cloud platforms fade out and back in on a cycle; this offsets each one's timing (seconds).
    float cycleOffset = 0.0f;
    // -1 on the main path. Platforms on a bonus side path store the main-path platform they branch from.
    int branchFrom = -1;

    float top() const { return centre.y + halfExtents.y; }
    bool isLift() const { return type == PlatformType::Lift; }
    AABB bounds() const { return AABB::fromCentre(centre, halfExtents); }
    // This part of the code is for the volume covered over the platform's whole movement cycle.
    AABB sweptBounds() const {
        return bounds().expanded(glm::abs(moveAxis) * moveAmplitude);
    }
};

struct LevelDesc {
    uint32_t seed = 0;
    int levelNumber = 1;                 // how far into the run this level is (1 = first)
    // Any platforms after the first pathCount belong to a bonus side path that leads to an extra life.
    std::vector<PlatformDesc> platforms; // This part of the code is for the in path order: [0] = start, [pathCount - 1] = goal
    int pathCount = 0;
    std::vector<glm::vec3> crystals;
    std::vector<glm::vec3> hearts;       // extra-life pick-ups at the end of side paths
    glm::vec3 spawn{0.0f};               // This part of the code is for the player's feet position
    float killHeight = -20.0f;           // This part of the code is for the falling below this respawns the player

    int goalIndex() const { return pathCount - 1; }
    const PlatformDesc& goal() const { return platforms[static_cast<size_t>(goalIndex())]; }
    bool hasBranch() const { return static_cast<int>(platforms.size()) > pathCount; }
};

struct GeneratorSettings {
    int platformCount = 22;
    float minGap = 1.2f;        // This part of the code is for the smallest edge-to-edge gap
    float reachSafety = 0.72f;  // This part of the code is for the use at most this fraction of the theoretical jump distance
    float maxRise = 1.3f;       // This part of the code is for the highest step up after a normal jump
    float maxDrop = 2.5f;
    float bounceRise = 4.0f;    // This part of the code is for the highest step up after a bounce pad
    float movingChance = 0.18f;
    float bounceChance = 0.10f;
    float crystalChance = 0.40f;
    float arcCrystalChance = 0.25f; // This part of the code is for the crystals floating above a gap
    int minCrystals = 6;
    float maxTurn = 0.7f;       // This part of the code is for the radians the path may turn per platform
    float maxHeading = 1.1f;    // This part of the code is for the path stays within +-this of "forward" (-Z) so it never loops back

    // Difficulty: later levels are longer and use the newer platform types.
    int extraPlatformsPerLevel = 2;
    int maxExtraPlatforms = 8;
    float crumblingChance = 0.12f;
    float liftChance = 0.12f;
    float cloudChance = 0.12f;
    float iceChance = 0.10f;
    float branchChance = 0.5f;  // chance of a bonus side path with an extra life
};

// This part of the code builds a winding path of floating platforms from a seed. Every jump is
// This part of the code is for the validated against JumpPhysics, so all generated levels are completable.
class LevelGenerator {
public:
    LevelGenerator(const JumpPhysics& physics, const GeneratorSettings& settings = {});

    // levelNumber (1, 2, 3...) sets the length and which platform types may appear.
    LevelDesc generate(uint32_t seed, int levelNumber = 1) const;

    int platformCountFor(int levelNumber) const;

    // This part of the code is for the true if a player standing on `from` can jump onto `to` (resting positions).
    // Lifts count at their best height: the player can wait for them.
    static bool isJumpReachable(const PlatformDesc& from, const PlatformDesc& to,
                                const JumpPhysics& physics, float safety);

    const GeneratorSettings& settings() const { return m_settings; }
    const JumpPhysics& physics() const { return m_physics; }

private:
    JumpPhysics m_physics;
    GeneratorSettings m_settings;
};

} // This part of the code is for the namespace sr
