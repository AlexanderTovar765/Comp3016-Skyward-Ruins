#include "game/Primitives.h"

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

} // This part of the code is for the namespace sr::primitives
