#include "game/Primitives.h"
#include "util/Noise.h"

#include <cmath>

namespace sr::primitives {

MeshData cube() {
    MeshData mesh;
    // This part of the code is for each face: normal, and the two in-plane axes used to build its corners.
    struct Face { glm::vec3 n, u, v; };
    const Face faces[6] = {
        {{ 1, 0, 0}, { 0, 0,-1}, {0, 1, 0}},
        {{-1, 0, 0}, { 0, 0, 1}, {0, 1, 0}},
        {{ 0, 1, 0}, { 1, 0, 0}, {0, 0,-1}},
        {{ 0,-1, 0}, { 1, 0, 0}, {0, 0, 1}},
        {{ 0, 0, 1}, { 1, 0, 0}, {0, 1, 0}},
        {{ 0, 0,-1}, {-1, 0, 0}, {0, 1, 0}},
    };
    for (const Face& f : faces) {
        const auto base = static_cast<uint32_t>(mesh.vertices.size());
        const glm::vec2 corners[4] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (const glm::vec2& c : corners) {
            Vertex vtx;
            vtx.position = f.n + f.u * c.x + f.v * c.y;
            vtx.normal = f.n;
            vtx.uv = (c + 1.0f) * 0.5f;
            mesh.vertices.push_back(vtx);
        }
        // This part of the code is for the counter-clockwise when viewed from outside.
        mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }
    return mesh;
}

MeshData plane(float size, int subdivisions) {
    MeshData mesh;
    const int n = subdivisions;
    for (int z = 0; z <= n; ++z) {
        for (int x = 0; x <= n; ++x) {
            const float fx = static_cast<float>(x) / n;
            const float fz = static_cast<float>(z) / n;
            mesh.vertices.push_back({{(fx - 0.5f) * size, 0.0f, (fz - 0.5f) * size}, {0, 1, 0}, {fx, fz}});
        }
    }
    for (int z = 0; z < n; ++z) {
        for (int x = 0; x < n; ++x) {
            const uint32_t i0 = z * (n + 1) + x;
            const uint32_t i1 = i0 + 1;
            const uint32_t i2 = i0 + (n + 1);
            const uint32_t i3 = i2 + 1;
            mesh.indices.insert(mesh.indices.end(), {i0, i2, i1, i1, i2, i3});
        }
    }
    return mesh;
}

float terrainHeight(const PerlinNoise& noise, float x, float z, float heightScale) {
    // Broad rolling hills plus sharper "ridged" detail for mountains.
    const float hills = noise.fbm(x * 0.008f, z * 0.008f, 5);
    const float ridge = 1.0f - std::abs(noise.fbm(x * 0.02f + 31.7f, z * 0.02f - 12.3f, 4));
    return heightScale * (hills + 0.35f * ridge * ridge);
}

MeshData terrain(const PerlinNoise& noise, int resolution, float size, float heightScale) {
    MeshData mesh = plane(size, resolution);
    const float eps = size / resolution;
    for (Vertex& v : mesh.vertices) {
        const float x = v.position.x;
        const float z = v.position.z;
        v.position.y = terrainHeight(noise, x, z, heightScale);
        // Normal from central differences of the height function.
        const float hl = terrainHeight(noise, x - eps, z, heightScale);
        const float hr = terrainHeight(noise, x + eps, z, heightScale);
        const float hd = terrainHeight(noise, x, z - eps, heightScale);
        const float hu = terrainHeight(noise, x, z + eps, heightScale);
        v.normal = glm::normalize(glm::vec3(hl - hr, 2.0f * eps, hd - hu));
        v.uv *= size / 8.0f; // detail texture repeats every 8 units
    }
    return mesh;
}

} // This part of the code is for the namespace sr::primitives
