#pragma once
#include "game/LevelGenerator.h"

#include <vector>

namespace sr {

// Runtime state of a generated level: moves the moving platforms over time,
// keeps their collision boxes up to date, and tracks which crystals have been
// collected and whether the exit portal is open. Contains no rendering code.
//
// Since playtest round 1 it also runs the newer platforms: crumbling platforms
// shake and fall after being stood on (then come back), cloud platforms fade out
// and back in on a cycle, and lifts move up and down. It also holds the extra-life hearts.
class Level {
public:
    struct Crystal {
        glm::vec3 position{0.0f};
        bool collected = false;
        float collectedAt = 0.0f; // level time when picked up (for the pop animation)
    };

    // Timings, public so the game, the HUD and the tests agree on them.
    static constexpr float kCrumbleShakeTime = 0.6f;   // stood on -> starts to fall
    static constexpr float kCrumbleFallTime = 2.0f;    // falling, before it comes back
    static constexpr float kCrumbleReturnTime = 0.4f;  // grows back into place
    static constexpr float kCloudPeriod = 5.0f;        // one full solid -> gone -> solid cycle
    static constexpr float kCloudSolidTime = 3.2f;     // solid for this long at the start of a cycle
    static constexpr float kCloudWarningTime = 1.0f;   // flickers for this long before going
    static constexpr float kCloudFadeTime = 0.3f;      // shrinks / grows over this long

    explicit Level(LevelDesc desc);

    // Advances time and moving platforms. Afterwards colliderDeltas() holds how
    // far each platform moved during this step, which lets the player ride them.
    void update(float dt);

    // Collects every crystal within `radius` of `point`. Returns how many.
    int collectNear(const glm::vec3& point, float radius);
    // The same for extra-life hearts.
    int collectHeartsNear(const glm::vec3& point, float radius);

    // Tell the level the player is standing on platform `index`. Starts a crumbling
    // platform's countdown; returns true if this call started it.
    bool standOn(int index);

    const LevelDesc& desc() const { return m_desc; }
    const std::vector<Crystal>& crystals() const { return m_crystals; }
    const std::vector<Crystal>& hearts() const { return m_hearts; }
    int collectedCount() const;
    int totalCrystals() const { return static_cast<int>(m_crystals.size()); }

    // The exit portal stands above the goal (last) platform and opens once every crystal is collected.
    bool portalOpen() const { return collectedCount() == totalCrystals(); }
    glm::vec3 portalPosition() const;
    float portalYaw() const; // turned to face the platform the player arrives from
    const std::vector<AABB>& colliders() const { return m_colliders; }
    const std::vector<glm::vec3>& colliderDeltas() const { return m_deltas; }

    // Platform centre blended between the previous and current step (for smooth rendering).
    glm::vec3 platformCentre(size_t index, float alpha) const;
    // Whether the player can stand on it right now (crumbled and faded platforms can't be).
    bool isSolid(size_t index) const { return m_solid[index] != 0; }
    // Drawing size, 0..1: clouds and returning platforms shrink and grow.
    float platformScale(size_t index) const;
    // 0..1: how strongly to flash a warning (shaking crumbling platform, cloud about to fade).
    float platformWarning(size_t index) const;

    float time() const { return m_time; }

private:
    // Crumbling platforms: stood on -> shaking -> falling -> returning -> idle.
    enum class Crumble { Idle, Shaking, Falling, Returning };
    struct CrumbleState {
        Crumble stage = Crumble::Idle;
        float timer = 0.0f; // time in the current stage
    };

    glm::vec3 centreAt(size_t index, float t) const;
    float cloudPhase(size_t index) const;

    LevelDesc m_desc;
    std::vector<Crystal> m_crystals;
    std::vector<glm::vec3> m_centres;
    std::vector<glm::vec3> m_prevCentres;
    std::vector<glm::vec3> m_deltas;
    std::vector<AABB> m_colliders;
    std::vector<char> m_solid;
    std::vector<CrumbleState> m_crumble;
    std::vector<Crystal> m_hearts;
    float m_time = 0.0f;
};

} // namespace sr
