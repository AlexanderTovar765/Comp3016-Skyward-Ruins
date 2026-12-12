#include "game/Pendulum.h"

#include <algorithm>

namespace sr {

void Pendulum::update(float dt, const glm::vec2& accel) {
    // Speeding up forwards swings it backwards; moving to the side swings it the other way.
    const glm::vec2 push(-kResponse * accel.x, kResponse * accel.y);
    const glm::vec2 angularAccel = -kStiffness * m_angle - kDamping * m_velocity + kStiffness * push;
    m_velocity += angularAccel * dt;
    m_angle += m_velocity * dt;
    m_angle = glm::clamp(m_angle, glm::vec2(-kMaxAngle), glm::vec2(kMaxAngle));
}

void Pendulum::reset() {
    m_angle = glm::vec2(0.0f);
    m_velocity = glm::vec2(0.0f);
}

} // namespace sr
