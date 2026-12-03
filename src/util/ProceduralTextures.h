#pragma once
#include <cstdint>
#include <vector>

namespace sr {

// CPU-side RGBA8 image. Kept free of OpenGL so generation can be unit-tested;
// gfx/Texture uploads it to the GPU.
struct ImageRGBA {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> pixels; // width * height * 4
};

// Seamlessly tiling "ancient stone block" texture (greyscale, tinted in the shader).
ImageRGBA makeStoneTexture(int size, uint32_t seed);

// Seamlessly tiling fine noise used as detail on the terrain.
ImageRGBA makeDetailTexture(int size, uint32_t seed);

} // namespace sr
