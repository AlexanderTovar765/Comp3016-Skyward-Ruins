#pragma once
#include "game/LevelGenerator.h"

#include <vector>

namespace sr {

// Runtime state of a generated level: moves the moving platforms over time,
// keeps their collision boxes up to date, and tracks which crystals have been
// collected and whether the exit portal is open. Contains no rendering code.
class Level {
public:
    struct Crystal {
        glm::vec3 position{0.0f};
        bool collected = false;
        float collectedAt = 0.0f; // level time when picked up (for the pop animation)
    };

    explicit Level(LevelDesc desc);

    // Advances time and moving platforms. Afterwards colliderDeltas() holds how
    // far each platform moved during this step, which lets the player ride them.
    void update(float dt);

    // Collects every crystal within `radius` of `point`. Returns how many.
    int collectNear(const glm::vec3& point, float radius);

    const LevelDesc& desc() const { return m_desc; }
    const std::vector<Crystal>& crystals() const { return m_crystals; }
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

    float time() const { return m_time; }

private:
    glm::vec3 centreAt(size_t index, float t) const;

    LevelDesc m_desc;
    std::vector<Crystal> m_crystals;
    std::vector<glm::vec3> m_centres;
    std::vector<glm::vec3> m_prevCentres;
    std::vector<glm::vec3> m_deltas;
    std::vector<AABB> m_colliders;
    float m_time = 0.0f;
};

} // namespace sr
