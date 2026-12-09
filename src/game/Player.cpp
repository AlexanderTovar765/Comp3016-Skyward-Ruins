#include "game/Player.h"

#include <algorithm>
#include <cmath>

namespace sr {

namespace {

// Shortest signed difference between two angles, in (-pi, pi].
float angleDelta(float from, float to) {
    constexpr float kPi = 3.14159265f;
    float d = std::fmod(to - from + kPi, 2.0f * kPi);
    if (d < 0.0f) {
        d += 2.0f * kPi;
    }
    return d - kPi;
}

} // namespace

Player::Player(const JumpPhysics& physics) : m_physics(physics) {}

void Player::reset(const glm::vec3& feet) {
    m_centre = feet + glm::vec3(0.0f, m_halfExtents.y + 0.01f, 0.0f);
    m_velocity = glm::vec3(0.0f);
    m_grounded = false;
    m_groundIndex = -1;
    m_coyoteTimer = 0.0f;
    m_jumpBufferTimer = 0.0f;
    m_canCutJump = false;
}

void Player::launch(float upwardSpeed) {
    m_velocity.y = upwardSpeed;
    m_grounded = false;
    m_groundIndex = -1;
    m_coyoteTimer = 0.0f;
    m_canCutJump = false;
}

PlayerEvents Player::update(float dt, const PlayerInput& input,
                            const std::vector<AABB>& colliders,
                            const std::vector<glm::vec3>& colliderDeltas) {
    PlayerEvents events;

    // 1. Ride moving platforms: move with whatever we were standing on.
    if (m_grounded && m_groundIndex >= 0 &&
        m_groundIndex < static_cast<int>(colliderDeltas.size())) {
        m_centre += colliderDeltas[m_groundIndex];
    }
    resolvePenetration(m_centre, m_halfExtents, colliders);

    // 2. Forgiveness timers (coyote time and jump buffering).
    m_jumpBufferTimer = input.jumpPressed ? kJumpBufferTime : std::max(0.0f, m_jumpBufferTimer - dt);
    m_coyoteTimer = m_grounded ? kCoyoteTime : std::max(0.0f, m_coyoteTimer - dt);

    // 3. Horizontal movement relative to the camera's yaw.
    const float yaw = input.cameraYaw;
    const glm::vec3 forward(-std::sin(yaw), 0.0f, -std::cos(yaw));
    const glm::vec3 right(std::cos(yaw), 0.0f, -std::sin(yaw));
    glm::vec2 move = input.move;
    if (glm::length(move) > 1.0f) {
        move = glm::normalize(move);
    }
    const glm::vec3 wish = forward * move.y + right * move.x;

    const glm::vec2 target(wish.x * m_physics.runSpeed, wish.z * m_physics.runSpeed);
    glm::vec2 horizontal(m_velocity.x, m_velocity.z);
    glm::vec2 diff = target - horizontal;
    // On ice (low traction) speeding up, slowing down and turning all take much longer.
    const float maxChange = (m_grounded ? kGroundAccel * input.traction : kAirAccel) * dt;
    if (glm::length(diff) > maxChange) {
        diff = glm::normalize(diff) * maxChange;
    }
    horizontal += diff;
    m_velocity.x = horizontal.x;
    m_velocity.z = horizontal.y;

    if (glm::length(wish) > 0.1f) {
        const float targetYaw = std::atan2(wish.x, wish.z);
        const float turn = 1.0f - std::exp(-14.0f * dt);
        m_facingYaw += angleDelta(m_facingYaw, targetYaw) * turn;
    }

    // 4. Jumping (buffered + coyote) and variable jump height.
    if (m_jumpBufferTimer > 0.0f && m_coyoteTimer > 0.0f) {
        m_velocity.y = m_physics.jumpSpeed;
        m_jumpBufferTimer = 0.0f;
        m_coyoteTimer = 0.0f;
        m_grounded = false;
        m_groundIndex = -1;
        m_canCutJump = true;
        events.jumped = true;
    }
    if (m_canCutJump && !input.jumpHeld && m_velocity.y > 0.0f) {
        m_velocity.y *= kJumpCutFactor;
        m_canCutJump = false;
    }
    if (m_velocity.y <= 0.0f) {
        m_canCutJump = false;
    }

    // 5. Gravity (semi-implicit Euler) and collision.
    m_velocity.y = std::max(m_velocity.y - m_physics.gravity * dt, -m_physics.maxFallSpeed);
    const float fallSpeed = -m_velocity.y;
    const bool wasGrounded = m_grounded;

    const CollisionResult hit = moveAndCollide(m_centre, m_halfExtents, m_velocity, m_velocity * dt, colliders);
    m_grounded = hit.grounded;
    m_groundIndex = hit.grounded ? hit.groundIndex : -1;

    if (m_grounded && !wasGrounded) {
        events.landed = true;
        events.landingSpeed = fallSpeed;
    }
    return events;
}

} // namespace sr
