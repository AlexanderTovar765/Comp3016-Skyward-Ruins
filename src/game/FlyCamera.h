#pragma once
#include <glm/glm.hpp>

namespace sr {

// This part of the code is for the free-flying first-person camera for inspecting generated levels.
// yaw = 0 looks towards -Z; pitch > 0 looks up.
// (Replaced by a third-person orbit camera once the player exists.)
class FlyCamera {
public:
    FlyCamera(const glm::vec3& position, float yaw, float pitch);

    void rotate(float deltaYaw, float deltaPitch);

    // This part of the code is for the `direction`: x = right, y = up, z = forward (each -1..1). Movement is
    // relative to where the camera looks; up/down is always world-vertical.
    void move(const glm::vec3& direction, float distance);

    glm::mat4 view() const;
    glm::mat4 projection(float aspect) const;

    const glm::vec3& position() const { return m_position; }
    glm::vec3 forward() const;
    glm::vec3 right() const;

    float fovDegrees = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 900.0f;

private:
    glm::vec3 m_position;
    float m_yaw;
    float m_pitch;
};

} // This part of the code is for the namespace sr
