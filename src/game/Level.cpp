#include "game/Level.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace sr {

Level::Level(LevelDesc desc) : m_desc(std::move(desc)) {
    for (const glm::vec3& c : m_desc.crystals) {
        m_crystals.push_back({c, false, 0.0f});
    }
    const size_t n = m_desc.platforms.size();
    m_centres.resize(n);
    m_deltas.assign(n, glm::vec3(0.0f));
    m_colliders.resize(n);
    for (size_t i = 0; i < n; ++i) {
        m_centres[i] = centreAt(i, 0.0f);
        m_colliders[i] = AABB::fromCentre(m_centres[i], m_desc.platforms[i].halfExtents);
    }
    m_prevCentres = m_centres;
}

glm::vec3 Level::centreAt(size_t index, float t) const {
    const PlatformDesc& p = m_desc.platforms[index];
    if (p.type != PlatformType::Moving) {
        return p.centre;
    }
    // Moving platforms swing side to side across the path:
    // centre + axis * amplitude * sin(speed * t + phase)
    return p.centre + p.moveAxis * (p.moveAmplitude * std::sin(p.moveSpeed * t + p.movePhase));
}

void Level::update(float dt) {
    m_time += dt;
    m_prevCentres = m_centres;
    for (size_t i = 0; i < m_centres.size(); ++i) {
        const glm::vec3 next = centreAt(i, m_time);
        m_deltas[i] = next - m_centres[i];
        m_centres[i] = next;
        m_colliders[i] = AABB::fromCentre(next, m_desc.platforms[i].halfExtents);
    }
}

int Level::collectNear(const glm::vec3& point, float radius) {
    int count = 0;
    for (Crystal& c : m_crystals) {
        if (!c.collected && glm::length(c.position - point) <= radius) {
            c.collected = true;
            c.collectedAt = m_time;
            ++count;
        }
    }
    return count;
}

int Level::collectedCount() const {
    return static_cast<int>(std::count_if(m_crystals.begin(), m_crystals.end(),
                                          [](const Crystal& c) { return c.collected; }));
}

glm::vec3 Level::portalPosition() const {
    const PlatformDesc& goal = m_desc.platforms.back();
    return {goal.centre.x, goal.top() + 1.6f, goal.centre.z};
}

float Level::portalYaw() const {
    const auto& platforms = m_desc.platforms;
    const glm::vec3 d = platforms[platforms.size() - 2].centre - platforms.back().centre;
    return std::atan2(d.x, d.z);
}

glm::vec3 Level::platformCentre(size_t index, float alpha) const {
    return glm::mix(m_prevCentres[index], m_centres[index], alpha);
}

} // namespace sr
