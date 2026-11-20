#pragma once
#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace sr {

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
};

// This part of the code is for the CPU-side geometry. gfx/Mesh uploads it to the GPU; keeping it separate means
// generation can be unit-tested without an OpenGL context.
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

namespace primitives {

// This part of the code is for the cube spanning [-1, 1] on every axis with per-face normals (scale by half-extents).
MeshData cube();

} // This part of the code is for the namespace primitives
} // namespace sr
