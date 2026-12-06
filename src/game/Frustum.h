#pragma once
#include "game/AABB.h"

#include <array>
#include <glm/glm.hpp>

namespace sr {

// View frustum as six planes, extracted from a view-projection matrix
// (Gribb & Hartmann method). Used to skip drawing objects that are off-screen.
class Frustum {
public:
    explicit Frustum(const glm::mat4& viewProjection) {
        // glm is column-major: row i of the matrix is (m[0][i], m[1][i], m[2][i], m[3][i]).
        auto row = [&](int i) {
            return glm::vec4(viewProjection[0][i], viewProjection[1][i], viewProjection[2][i], viewProjection[3][i]);
        };
        const glm::vec4 r0 = row(0), r1 = row(1), r2 = row(2), r3 = row(3);
        m_planes = {r3 + r0, r3 - r0, r3 + r1, r3 - r1, r3 + r2, r3 - r2};
        for (glm::vec4& p : m_planes) {
            p /= glm::length(glm::vec3(p));
        }
    }

    // Conservative test: false only if the box is entirely outside one plane.
    bool intersects(const AABB& box) const {
        for (const glm::vec4& p : m_planes) {
            // The box corner furthest along the plane normal ("positive vertex").
            const glm::vec3 positive(p.x >= 0.0f ? box.max.x : box.min.x,
                                     p.y >= 0.0f ? box.max.y : box.min.y,
                                     p.z >= 0.0f ? box.max.z : box.min.z);
            if (glm::dot(glm::vec3(p), positive) + p.w < 0.0f) {
                return false;
            }
        }
        return true;
    }

private:
    std::array<glm::vec4, 6> m_planes{};
};

} // namespace sr
