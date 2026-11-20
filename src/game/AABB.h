#pragma once
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

namespace sr {

// This part of the code is for the axis-aligned bounding box, used for collision, frustum culling and level layout.
struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    static AABB fromCentre(const glm::vec3& centre, const glm::vec3& halfExtents) {
        return {centre - halfExtents, centre + halfExtents};
    }

    glm::vec3 centre() const { return (min + max) * 0.5f; }
    glm::vec3 halfExtents() const { return (max - min) * 0.5f; }

    // This part of the code is for the strict overlap test: boxes that merely touch on a face do NOT intersect.
    // This lets a resting player sit exactly on a platform without "colliding".
    bool intersects(const AABB& o) const {
        return min.x < o.max.x && max.x > o.min.x &&
               min.y < o.max.y && max.y > o.min.y &&
               min.z < o.max.z && max.z > o.min.z;
    }

    bool contains(const glm::vec3& p) const {
        return p.x >= min.x && p.x <= max.x &&
               p.y >= min.y && p.y <= max.y &&
               p.z >= min.z && p.z <= max.z;
    }

    AABB expanded(const glm::vec3& amount) const { return {min - amount, max + amount}; }
};

// This part of the code is for the shortest distance between two boxes' footprints on the XZ plane (0 if they overlap).
inline float horizontalGap(const AABB& a, const AABB& b) {
    const float dx = std::max({0.0f, b.min.x - a.max.x, a.min.x - b.max.x});
    const float dz = std::max({0.0f, b.min.z - a.max.z, a.min.z - b.max.z});
    return std::sqrt(dx * dx + dz * dz);
}

// This part of the code is for the world-space AABB that encloses `box` after transformation by `m`
// (Arvo's method: cheaper than transforming all eight corners).
inline AABB transformAABB(const AABB& box, const glm::mat4& m) {
    const glm::vec3 c = glm::vec3(m * glm::vec4(box.centre(), 1.0f));
    const glm::vec3 h = box.halfExtents();
    glm::vec3 e(0.0f);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            e[i] += std::abs(m[j][i]) * h[j];
        }
    }
    return {c - e, c + e};
}

} // This part of the code is for the namespace sr
