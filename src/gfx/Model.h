#pragma once
#include "game/AABB.h"
#include "gfx/Mesh.h"

#include <string>
#include <vector>

namespace sr {

// A model file (e.g. .obj + .mtl) loaded through Assimp. Each Assimp mesh
// becomes one Part carrying its material's diffuse and emissive colours.
class Model {
public:
    struct Part {
        Mesh mesh;
        glm::vec3 diffuse{1.0f};
        glm::vec3 emissive{0.0f};
    };

    explicit Model(const std::string& path);

    const std::vector<Part>& parts() const { return m_parts; }
    const AABB& bounds() const { return m_bounds; } // in model space

private:
    std::vector<Part> m_parts;
    AABB m_bounds;
};

} // namespace sr
