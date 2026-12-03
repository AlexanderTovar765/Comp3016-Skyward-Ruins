#include "util/Noise.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>

namespace sr {

PerlinNoise::PerlinNoise(uint32_t seed) {
    std::array<uint8_t, 256> p{};
    std::iota(p.begin(), p.end(), static_cast<uint8_t>(0));
    std::mt19937 rng(seed);
    std::shuffle(p.begin(), p.end(), rng);
    // Duplicate the table so lookups of (index + 1) never need wrapping.
    for (int i = 0; i < 512; ++i) {
        m_perm[i] = p[i & 255];
    }
}

float PerlinNoise::gradient(uint8_t hash, float x, float y) {
    // Eight unit-length gradient directions.
    constexpr float d = 0.70710678f;
    static const float gx[8] = {1.0f, -1.0f, 0.0f, 0.0f, d, -d, d, -d};
    static const float gy[8] = {0.0f, 0.0f, 1.0f, -1.0f, d, d, -d, -d};
    const int h = hash & 7;
    return gx[h] * x + gy[h] * y;
}

float PerlinNoise::noise(float x, float y) const {
    const float fx = std::floor(x);
    const float fy = std::floor(y);
    const int xi = static_cast<int>(fx) & 255;
    const int yi = static_cast<int>(fy) & 255;
    const float xf = x - fx;
    const float yf = y - fy;

    const uint8_t aa = m_perm[m_perm[xi] + yi];
    const uint8_t ab = m_perm[m_perm[xi] + yi + 1];
    const uint8_t ba = m_perm[m_perm[xi + 1] + yi];
    const uint8_t bb = m_perm[m_perm[xi + 1] + yi + 1];

    const float u = fade(xf);
    const float v = fade(yf);

    const float x1 = lerp(gradient(aa, xf, yf), gradient(ba, xf - 1.0f, yf), u);
    const float x2 = lerp(gradient(ab, xf, yf - 1.0f), gradient(bb, xf - 1.0f, yf - 1.0f), u);

    // With unit gradients the theoretical range is [-sqrt(0.5), sqrt(0.5)];
    // rescale so callers can rely on [-1, 1].
    return std::clamp(lerp(x1, x2, v) * 1.41421356f, -1.0f, 1.0f);
}

float PerlinNoise::fbm(float x, float y, int octaves, float lacunarity, float gain) const {
    float sum = 0.0f;
    float amplitude = 1.0f;
    float frequency = 1.0f;
    float norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += amplitude * noise(x * frequency, y * frequency);
        norm += amplitude;
        amplitude *= gain;
        frequency *= lacunarity;
    }
    return norm > 0.0f ? sum / norm : 0.0f;
}

} // namespace sr
