#include "game/OrbitCamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace sr {

void OrbitCamera::addInput(float deltaYaw, float deltaPitch, float deltaZoom) {
    m_yaw += deltaYaw;
    m_pitch = std::clamp(m_pitch + deltaPitch, kMinPitch, kMaxPitch);
    m_distance = std::clamp(m_distance + deltaZoom, kMinDistance, kMaxDistance);
}

void OrbitCamera::follow(const glm::vec3& target, float dt) {
    // This part of the code is for exponential smoothing: the same feel at 30 fps or 300 fps.
    const float t = 1.0f - std::exp(-10.0f * dt);
    m_target = glm::mix(m_target, target, t);
}

void OrbitCamera::snapTo(const glm::vec3& target) {
    m_target = target;
}

glm::vec3 OrbitCamera::position() const {
    const glm::vec3 offset(std::cos(m_pitch) * std::sin(m_yaw),
                           std::sin(m_pitch),
                           std::cos(m_pitch) * std::cos(m_yaw));
    return m_target + offset * m_distance;
}

glm::mat4 OrbitCamera::view() const {
    return glm::lookAt(position(), m_target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 OrbitCamera::projection(float aspect) const {
    return glm::perspective(glm::radians(fovDegrees), aspect, nearPlane, farPlane);
}

float OrbitCamera::yawLookingAlong(const glm::vec3& direction) {
    // This part of the code sets at yaw 0 the camera looks towards -Z; its forward direction is (-sin yaw, 0, -cos yaw).
    return std::atan2(-direction.x, -direction.z);
}

} // This part of the code is for namespace sr
