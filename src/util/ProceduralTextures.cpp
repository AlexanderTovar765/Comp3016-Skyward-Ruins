#include "util/ProceduralTextures.h"
#include "util/Noise.h"

#include <algorithm>
#include <cmath>

namespace sr {

namespace {

// Makes any noise function tile over a period of `period` units by blending
// four shifted copies (bilinear weights). Avoids visible seams with GL_REPEAT.
template <typename F>
float tileable(F&& f, float x, float y, float period) {
    const float u = x / period;
    const float v = y / period;
    return f(x, y) * (1.0f - u) * (1.0f - v) +
           f(x - period, y) * u * (1.0f - v) +
           f(x, y - period) * (1.0f - u) * v +
           f(x - period, y - period) * u * v;
}

uint8_t toByte(float v) {
    return static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

} // namespace

ImageRGBA makeStoneTexture(int size, uint32_t seed) {
    ImageRGBA img;
    img.width = img.height = size;
    img.pixels.resize(static_cast<size_t>(size) * size * 4);

    PerlinNoise noise(seed);
    const float period = 8.0f;          // noise units across the whole texture
    const int blocksPerSide = 4;        // stone blocks per tile
    const float blockSize = static_cast<float>(size) / blocksPerSide;

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float nx = static_cast<float>(x) / size * period;
            const float ny = static_cast<float>(y) / size * period;

            float n = tileable([&](float a, float b) { return noise.fbm(a, b, 4); }, nx, ny, period);
            float value = 0.72f + 0.18f * n;

            // Running-bond brick pattern: offset every other row by half a block.
            const int row = static_cast<int>(y / blockSize);
            const float offset = (row % 2) ? blockSize * 0.5f : 0.0f;
            const float bx = std::fmod(static_cast<float>(x) + offset, blockSize);
            const float by = std::fmod(static_cast<float>(y), blockSize);
            const float edge = std::min(std::min(bx, blockSize - bx), std::min(by, blockSize - by));
            const float mortar = 1.0f - std::clamp(edge / 2.5f, 0.0f, 1.0f);
            value *= 1.0f - 0.45f * mortar;

            // Per-block brightness variation so blocks read as separate stones.
            const int col = static_cast<int>((static_cast<float>(x) + offset) / blockSize) % blocksPerSide;
            const float blockVar = 0.08f * noise.noise(col * 3.7f + 0.5f, row * 5.3f + 0.5f);
            value += blockVar;

            const size_t i = (static_cast<size_t>(y) * size + x) * 4;
            img.pixels[i + 0] = toByte(value);
            img.pixels[i + 1] = toByte(value * 0.97f);
            img.pixels[i + 2] = toByte(value * 0.92f);
            img.pixels[i + 3] = 255;
        }
    }
    return img;
}

ImageRGBA makeDetailTexture(int size, uint32_t seed) {
    ImageRGBA img;
    img.width = img.height = size;
    img.pixels.resize(static_cast<size_t>(size) * size * 4);

    PerlinNoise noise(seed);
    const float period = 16.0f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float nx = static_cast<float>(x) / size * period;
            const float ny = static_cast<float>(y) / size * period;
            const float n = tileable([&](float a, float b) { return noise.fbm(a, b, 5); }, nx, ny, period);
            const uint8_t v = toByte(0.5f + 0.5f * n);
            const size_t i = (static_cast<size_t>(y) * size + x) * 4;
            img.pixels[i + 0] = v;
            img.pixels[i + 1] = v;
            img.pixels[i + 2] = v;
            img.pixels[i + 3] = 255;
        }
    }
    return img;
}

} // namespace sr
