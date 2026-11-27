#pragma once
#include "game/LevelGenerator.h"

#include <vector>

namespace sr {

// Runtime state of a generated level: moves the moving platforms over time and
// keeps their collision boxes up to date. Contains no rendering code.
// (Crystal tracking is added in milestone 3.)
class Level {
public:
    explicit Level(LevelDesc desc);

    // Advances time and moving platforms. Afterwards colliderDeltas() holds how
    // far each platform moved during this step, which lets the player ride them.
    void update(float dt);

    const LevelDesc& desc() const { return m_desc; }
    const std::vector<AABB>& colliders() const { return m_colliders; }
    const std::vector<glm::vec3>& colliderDeltas() const { return m_deltas; }

    // Platform centre blended between the previous and current step (for smooth rendering).
    glm::vec3 platformCentre(size_t index, float alpha) const;

    float time() const { return m_time; }

private:
    glm::vec3 centreAt(size_t index, float t) const;

    LevelDesc m_desc;
    std::vector<glm::vec3> m_centres;
    std::vector<glm::vec3> m_prevCentres;
    std::vector<glm::vec3> m_deltas;
    std::vector<AABB> m_colliders;
    float m_time = 0.0f;
};

} // namespace sr
