#include "game/FlyCamera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace sr {

namespace {
constexpr float kMaxPitch = 1.5f; // This part of the code is for having the camera just under 90 degrees, so the view never flips
}

FlyCamera::FlyCamera(const glm::vec3& position, float yaw, float pitch)
    : m_position(position), m_yaw(yaw), m_pitch(pitch) {}

void FlyCamera::rotate(float deltaYaw, float deltaPitch) {
    m_yaw += deltaYaw;
    m_pitch = std::clamp(m_pitch + deltaPitch, -kMaxPitch, kMaxPitch);
}

glm::vec3 FlyCamera::forward() const {
    return {-std::sin(m_yaw) * std::cos(m_pitch), std::sin(m_pitch), -std::cos(m_yaw) * std::cos(m_pitch)};
}

glm::vec3 FlyCamera::right() const {
    return {std::cos(m_yaw), 0.0f, -std::sin(m_yaw)};
}

void FlyCamera::move(const glm::vec3& direction, float distance) {
    m_position += (right() * direction.x + glm::vec3(0.0f, 1.0f, 0.0f) * direction.y + forward() * direction.z) * distance;
}

glm::mat4 FlyCamera::view() const {
    return glm::lookAt(m_position, m_position + forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 FlyCamera::projection(float aspect) const {
    return glm::perspective(glm::radians(fovDegrees), aspect, nearPlane, farPlane);
}

} // This part of the code is for the namespace sr
