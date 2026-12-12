#pragma once
#include "game/Physics.h"

#include <glm/glm.hpp>
#include <vector>

namespace sr {

// One fixed-step worth of player intent, already translated from devices.
struct PlayerInput {
    glm::vec2 move{0.0f};     // x = strafe right, y = forward; length <= 1
    bool jumpPressed = false; // pressed since the previous step
    bool jumpHeld = false;
    float cameraYaw = 0.0f;   // movement is relative to the camera
    float traction = 1.0f;    // grip on the ground: 1 = normal, lower = slippery (ice)
};

// Things that happened during a step, so the game can play sounds/animations
// without the Player knowing about audio or rendering.
struct PlayerEvents {
    bool jumped = false;
    bool landed = false;
    float landingSpeed = 0.0f;
};

class Player {
public:
    explicit Player(const JumpPhysics& physics);

    // Places the player with their feet at `feet`, at rest.
    void reset(const glm::vec3& feet);

    // `colliderDeltas[i]` is how far collider i moved this step; used to carry
    // the player along with moving platforms.
    PlayerEvents update(float dt, const PlayerInput& input,
                        const std::vector<AABB>& colliders,
                        const std::vector<glm::vec3>& colliderDeltas);

    // Instantly sets upward speed (bounce pads). Cannot be cut short.
    void launch(float upwardSpeed);

    const glm::vec3& centre() const { return m_centre; }
    glm::vec3 feet() const { return m_centre - glm::vec3(0.0f, m_halfExtents.y, 0.0f); }
    const glm::vec3& velocity() const { return m_velocity; }
    const glm::vec3& halfExtents() const { return m_halfExtents; }
    AABB bounds() const { return AABB::fromCentre(m_centre, m_halfExtents); }
    bool isGrounded() const { return m_grounded; }
    int groundIndex() const { return m_groundIndex; }
    float facingYaw() const { return m_facingYaw; }
    // Moves the player sideways without touching its speed, e.g. out of the lighthouse tower.
    void nudge(const glm::vec3& offset) { m_centre += offset; }
    // Turns the player to face `yaw` (in the same convention as facingYaw), e.g. after a restart.
    void setFacingYaw(float yaw) { m_facingYaw = yaw; }

    // Tuning (public so tests and the game can reason about it)
    static constexpr float kCoyoteTime = 0.10f;     // can still jump this long after leaving a ledge
    static constexpr float kJumpBufferTime = 0.12f; // jump pressed slightly before landing still counts
    static constexpr float kGroundAccel = 60.0f;
    static constexpr float kAirAccel = 28.0f;
    static constexpr float kJumpCutFactor = 0.5f;   // releasing jump early gives a short hop

private:
    JumpPhysics m_physics;
    glm::vec3 m_halfExtents{0.35f, 0.7f, 0.35f};
    glm::vec3 m_centre{0.0f};
    glm::vec3 m_velocity{0.0f};
    bool m_grounded = false;
    int m_groundIndex = -1;
    float m_facingYaw = 0.0f;
    float m_coyoteTimer = 0.0f;
    float m_jumpBufferTimer = 0.0f;
    bool m_canCutJump = false;
};

} // namespace sr
