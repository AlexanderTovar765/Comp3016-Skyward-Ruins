#pragma once
#include <glm/glm.hpp>

namespace sr {

// Third-person camera that orbits a target (the player) on a sphere.
// yaw = 0 places the camera behind the target looking towards -Z.
class OrbitCamera {
public:
    void addInput(float deltaYaw, float deltaPitch, float deltaZoom);

    // Smoothly moves the orbit centre towards `target` (frame-rate independent).
    void follow(const glm::vec3& target, float dt);
    void snapTo(const glm::vec3& target);

    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;
    glm::vec3 position() const;

    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }
    float distance() const { return m_distance; }
    void setYaw(float yaw) { m_yaw = yaw; }

    // The yaw that puts the camera behind the player looking along `direction`
    // (only x and z are used). Used to face the way forward after a restart or a fall.
    static float yawLookingAlong(const glm::vec3& direction);

    float nearPlane = 0.1f;
    float farPlane = 900.0f;
    float fovDegrees = 60.0f;

    static constexpr float kMinPitch = -0.15f;
    static constexpr float kMaxPitch = 1.25f;
    static constexpr float kMinDistance = 4.0f;
    static constexpr float kMaxDistance = 18.0f;

private:
    glm::vec3 m_target{0.0f};
    float m_yaw = 0.0f;
    float m_pitch = 0.38f;
    float m_distance = 9.0f;
};

} // namespace sr
