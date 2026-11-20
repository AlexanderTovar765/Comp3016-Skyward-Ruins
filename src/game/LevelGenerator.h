#pragma once
#include "game/AABB.h"
#include "game/Physics.h"

#include <cstdint>
#include <vector>

namespace sr {

enum class PlatformType { Start, Normal, Moving, Bounce, Goal };

struct PlatformDesc {
    glm::vec3 centre{0.0f};      // This part of the code is for the resting / mid-point position
    glm::vec3 halfExtents{1.0f};
    PlatformType type = PlatformType::Normal;

    // This part of the code is for the moving platforms oscillate: centre + moveAxis * amplitude * sin(speed * t + phase)
    glm::vec3 moveAxis{0.0f};
    float moveAmplitude = 0.0f;
    float moveSpeed = 0.0f;
    float movePhase = 0.0f;

    float top() const { return centre.y + halfExtents.y; }
    AABB bounds() const { return AABB::fromCentre(centre, halfExtents); }
    // This part of the code is for the volume covered over the platform's whole movement cycle.
    AABB sweptBounds() const {
        return bounds().expanded(glm::abs(moveAxis) * moveAmplitude);
    }
};

struct LevelDesc {
    uint32_t seed = 0;
    std::vector<PlatformDesc> platforms; // This part of the code is for the in path order: [0] = start, back() = goal
    std::vector<glm::vec3> crystals;
    glm::vec3 spawn{0.0f};               // This part of the code is for the player's feet position
    float killHeight = -20.0f;           // This part of the code is for the falling below this respawns the player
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
};

// This part of the code builds a winding path of floating platforms from a seed. Every jump is
// This part of the code is for the validated against JumpPhysics, so all generated levels are completable.
class LevelGenerator {
public:
    LevelGenerator(const JumpPhysics& physics, const GeneratorSettings& settings = {});

    LevelDesc generate(uint32_t seed) const;

    // This part of the code is for the true if a player standing on `from` can jump onto `to` (resting positions).
    static bool isJumpReachable(const PlatformDesc& from, const PlatformDesc& to,
                                const JumpPhysics& physics, float safety);

    const GeneratorSettings& settings() const { return m_settings; }
    const JumpPhysics& physics() const { return m_physics; }

private:
    JumpPhysics m_physics;
    GeneratorSettings m_settings;
};

} // This part of the code is for the namespace sr
