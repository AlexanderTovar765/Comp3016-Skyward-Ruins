#pragma once
#include <array>
#include <cstdint>

namespace sr {

// Classic 2D gradient (Perlin) noise with a seeded permutation table.
// Used for the terrain heightmap and the procedural textures.
class PerlinNoise {
public:
    explicit PerlinNoise(uint32_t seed = 1337u);

    // Single octave, result in [-1, 1].
    float noise(float x, float y) const;

    // Fractal Brownian motion: several octaves summed, normalised to [-1, 1].
    float fbm(float x, float y, int octaves, float lacunarity = 2.0f, float gain = 0.5f) const;

private:
    std::array<uint8_t, 512> m_perm{};

    static float fade(float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); }
    static float lerp(float a, float b, float t) { return a + t * (b - a); }
    static float gradient(uint8_t hash, float x, float y);
};

} // namespace sr
