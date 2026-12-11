#include "game/Lighthouse.h"

#include <algorithm>

namespace sr {

float Lighthouse::fuelFor(int pathPlatforms) {
    // About 4 seconds per platform, plus some spare for looking around.
    return 30.0f + 4.0f * static_cast<float>(std::max(pathPlatforms, 0));
}

void Lighthouse::reset(float fuel) {
    m_maxFuel = std::max(fuel, 1.0f);
    m_fuel = m_maxFuel;
    m_ignited = false;
    m_ignitionTimer = 0.0f;
}

bool Lighthouse::update(float dt) {
    if (m_ignited) {
        m_ignitionTimer = std::min(m_ignitionTimer + dt, kIgnitionTime);
        return false;
    }
    m_fuel -= dt;
    if (m_fuel > 0.0f) {
        return false;
    }
    m_fuel = m_maxFuel * kRekindleFraction; // gone out: the cost is a life, then it is relit part-way
    return true;
}

void Lighthouse::addFuel(float seconds) {
    if (!m_ignited) {
        m_fuel = std::min(m_fuel + seconds, m_maxFuel);
    }
}

void Lighthouse::ignite() {
    if (!m_ignited) {
        m_ignited = true;
        m_ignitionTimer = 0.0f;
    }
}

float Lighthouse::ignition() const {
    return m_ignited ? m_ignitionTimer / kIgnitionTime : 0.0f;
}

} // namespace sr
