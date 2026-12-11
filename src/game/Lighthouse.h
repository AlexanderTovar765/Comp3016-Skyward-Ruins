#pragma once

namespace sr {

// The lighthouse at the end of each level (Lightkeeper update). While the player is
// gathering light, its fire slowly burns down; if it goes out, the dark takes a life and
// it is rekindled part-way. Each light particle collected feeds it a little. Delivering
// all the light ignites it: a short ignition, then it stays lit. Contains no rendering
// code, so it is unit-tested directly.
class Lighthouse {
public:
    static constexpr float kIgnitionTime = 3.0f;    // seconds from delivery to fully lit
    static constexpr float kFuelPerParticle = 4.0f; // seconds of fuel each light particle adds
    static constexpr float kRekindleFraction = 0.5f; // how full it is after going out

    // How long the fire lasts on a level with `pathPlatforms` platforms on its main path.
    static float fuelFor(int pathPlatforms);

    // A new level: full fuel, not lit.
    void reset(float fuel);

    // Burns fuel (or, once ignited, moves the ignition on). Returns true on the step the
    // fire goes out; it is then rekindled to kRekindleFraction straight away.
    bool update(float dt);

    // A light particle was collected: more fuel, up to the maximum.
    void addFuel(float seconds);

    // All the light has been delivered: starts the ignition.
    void ignite();

    float fuel() const { return m_fuel; }
    float maxFuel() const { return m_maxFuel; }
    float fraction() const { return m_maxFuel > 0.0f ? m_fuel / m_maxFuel : 0.0f; }
    bool ignited() const { return m_ignited; }
    // 0 when not ignited, rising to 1 over kIgnitionTime.
    float ignition() const;
    bool fullyLit() const { return m_ignited && m_ignitionTimer >= kIgnitionTime; }

private:
    float m_fuel = 0.0f;
    float m_maxFuel = 0.0f;
    bool m_ignited = false;
    float m_ignitionTimer = 0.0f;
};

} // namespace sr
