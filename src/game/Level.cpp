#include "game/Level.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace sr {

namespace {

// Where a platform's collision box goes while it can't be stood on: far below everything,
// so the player's collision code needs no special case for it.
AABB switchedOff() {
    return AABB::fromCentre(glm::vec3(0.0f, -100000.0f, 0.0f), glm::vec3(0.01f));
}

constexpr float kCrumbleGravity = 20.0f; // how fast a crumbled platform falls away

} // namespace

Level::Level(LevelDesc desc) : m_desc(std::move(desc)) {
    for (const glm::vec3& c : m_desc.crystals) {
        m_crystals.push_back({c, false, 0.0f});
    }
    for (const glm::vec3& h : m_desc.hearts) {
        m_hearts.push_back({h, false, 0.0f});
    }
    const size_t n = m_desc.platforms.size();
    m_centres.resize(n);
    m_deltas.assign(n, glm::vec3(0.0f));
    m_colliders.resize(n);
    m_solid.assign(n, 1);
    m_crumble.assign(n, CrumbleState{});
    for (size_t i = 0; i < n; ++i) {
        m_centres[i] = centreAt(i, 0.0f);
        m_colliders[i] = AABB::fromCentre(m_centres[i], m_desc.platforms[i].halfExtents);
    }
    m_prevCentres = m_centres;
}

float Level::cloudPhase(size_t index) const {
    return std::fmod(m_time + m_desc.platforms[index].cycleOffset, kCloudPeriod);
}

bool Level::standOn(int index) {
    if (index < 0 || index >= static_cast<int>(m_crumble.size()) ||
        m_desc.platforms[static_cast<size_t>(index)].type != PlatformType::Crumbling) {
        return false;
    }
    CrumbleState& c = m_crumble[static_cast<size_t>(index)];
    if (c.stage != Crumble::Idle) {
        return false;
    }
    c.stage = Crumble::Shaking;
    c.timer = 0.0f;
    return true;
}

float Level::platformScale(size_t index) const {
    const PlatformDesc& p = m_desc.platforms[index];
    if (p.type == PlatformType::Crumbling && m_crumble[index].stage == Crumble::Returning) {
        return std::clamp(m_crumble[index].timer / kCrumbleReturnTime, 0.0f, 1.0f);
    }
    if (p.type == PlatformType::Cloud) {
        const float ph = cloudPhase(index);
        if (ph < kCloudSolidTime) return 1.0f;
        if (ph < kCloudSolidTime + kCloudFadeTime) return 1.0f - (ph - kCloudSolidTime) / kCloudFadeTime;
        if (ph > kCloudPeriod - kCloudFadeTime) return (ph - (kCloudPeriod - kCloudFadeTime)) / kCloudFadeTime;
        return 0.0f;
    }
    return 1.0f;
}

float Level::platformWarning(size_t index) const {
    const PlatformDesc& p = m_desc.platforms[index];
    if (p.type == PlatformType::Crumbling && m_crumble[index].stage == Crumble::Shaking) {
        return 1.0f;
    }
    if (p.type == PlatformType::Cloud) {
        const float ph = cloudPhase(index);
        if (ph > kCloudSolidTime - kCloudWarningTime && ph < kCloudSolidTime) {
            return 0.5f + 0.5f * std::sin(ph * 25.0f); // flicker
        }
    }
    return 0.0f;
}

glm::vec3 Level::centreAt(size_t index, float t) const {
    const PlatformDesc& p = m_desc.platforms[index];
    if (p.type == PlatformType::Crumbling) {
        const CrumbleState& c = m_crumble[index];
        if (c.stage == Crumble::Shaking) {
            // A small, fast wobble so it looks about to give way.
            return p.centre + glm::vec3(0.06f * std::sin(t * 70.0f), 0.0f, 0.06f * std::cos(t * 55.0f));
        }
        if (c.stage == Crumble::Falling) {
            return p.centre - glm::vec3(0.0f, 0.5f * kCrumbleGravity * c.timer * c.timer, 0.0f);
        }
        return p.centre;
    }
    if (p.type != PlatformType::Moving && p.type != PlatformType::Lift) {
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
        const PlatformDesc& p = m_desc.platforms[i];
        bool solid = true;
        bool jumped = false; // moved back into place this step: not something to ride

        if (p.type == PlatformType::Crumbling) {
            CrumbleState& c = m_crumble[i];
            c.timer += dt;
            if (c.stage == Crumble::Shaking && c.timer >= kCrumbleShakeTime) {
                c = {Crumble::Falling, 0.0f};
            } else if (c.stage == Crumble::Falling && c.timer >= kCrumbleFallTime) {
                c = {Crumble::Returning, 0.0f};
                jumped = true;
            } else if (c.stage == Crumble::Returning && c.timer >= kCrumbleReturnTime) {
                c = {Crumble::Idle, 0.0f};
            }
            solid = c.stage == Crumble::Idle || c.stage == Crumble::Shaking;
        } else if (p.type == PlatformType::Cloud) {
            // Solid until it has shrunk to half size, and again once it has grown back to half,
            // so what the player sees matches what they can stand on.
            const float ph = cloudPhase(i);
            solid = ph < kCloudSolidTime + 0.5f * kCloudFadeTime || ph > kCloudPeriod - 0.5f * kCloudFadeTime;
        }

        const glm::vec3 next = centreAt(i, m_time);
        m_deltas[i] = (solid && !jumped) ? next - m_centres[i] : glm::vec3(0.0f);
        m_centres[i] = next;
        m_solid[i] = solid ? 1 : 0;
        m_colliders[i] = solid ? AABB::fromCentre(next, p.halfExtents) : switchedOff();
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

int Level::collectHeartsNear(const glm::vec3& point, float radius) {
    int count = 0;
    for (Crystal& h : m_hearts) {
        if (!h.collected && glm::length(h.position - point) <= radius) {
            h.collected = true;
            h.collectedAt = m_time;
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
    const PlatformDesc& goal = m_desc.goal();
    return {goal.centre.x, goal.top() + 1.6f, goal.centre.z};
}

float Level::portalYaw() const {
    const auto& platforms = m_desc.platforms;
    const size_t goal = static_cast<size_t>(m_desc.goalIndex());
    const glm::vec3 d = platforms[goal - 1].centre - platforms[goal].centre;
    return std::atan2(d.x, d.z);
}

glm::vec3 Level::platformCentre(size_t index, float alpha) const {
    return glm::mix(m_prevCentres[index], m_centres[index], alpha);
}

} // namespace sr
