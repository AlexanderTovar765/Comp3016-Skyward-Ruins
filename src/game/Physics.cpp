#include "game/Physics.h"

#include <algorithm>
#include <cmath>

namespace sr {

namespace {
constexpr float kSkin = 1e-4f; // tiny gap left after resolving, avoids re-colliding next step
}

float JumpPhysics::maxHorizontalReach(float dy, float launchSpeed) const {
    // This part of the code is for the height over time: y(t) = v*t - g*t^2/2. Solve y(t) = dy for the later
    // This part of the code is for the (descending) root, then distance = runSpeed * t.
    const float disc = launchSpeed * launchSpeed - 2.0f * gravity * dy;
    if (disc < 0.0f) {
        return 0.0f;
    }
    const float t = (launchSpeed + std::sqrt(disc)) / gravity;
    return runSpeed * t;
}

void resolvePenetration(glm::vec3& centre, const glm::vec3& halfExtents,
                        const std::vector<AABB>& colliders) {
    for (const AABB& c : colliders) {
        const AABB box = AABB::fromCentre(centre, halfExtents);
        if (!box.intersects(c)) {
            continue;
        }
        // Find the smallest push that separates the boxes.
        float bestPush = 0.0f;
        int bestAxis = -1;
        for (int axis = 0; axis < 3; ++axis) {
            const float pushPos = c.max[axis] - box.min[axis]; // push towards +axis
            const float pushNeg = box.max[axis] - c.min[axis]; // push towards -axis
            const float push = (pushPos < pushNeg) ? pushPos : -pushNeg;
            if (bestAxis < 0 || std::abs(push) < std::abs(bestPush)) {
                bestPush = push;
                bestAxis = axis;
            }
        }
        centre[bestAxis] += bestPush + (bestPush > 0.0f ? kSkin : -kSkin);
    }
}

CollisionResult moveAndCollide(glm::vec3& centre, const glm::vec3& halfExtents,
                               glm::vec3& velocity, const glm::vec3& displacement,
                               const std::vector<AABB>& colliders) {
    CollisionResult result;

    // Anti-tunnelling: split the move into sub-steps no longer than the box's
    // smallest half-extent, so a fast object can't skip over a thin collider.
    const float maxStep = std::max(0.05f, std::min({halfExtents.x, halfExtents.y, halfExtents.z}));
    const float longest = std::max({std::abs(displacement.x), std::abs(displacement.y), std::abs(displacement.z)});
    const int subSteps = std::max(1, static_cast<int>(std::ceil(longest / maxStep)));
    const glm::vec3 step = displacement / static_cast<float>(subSteps);
    bool blocked[3] = {false, false, false};

    // Horizontal axes first so walking off a ledge and landing behave predictably.
    const int axes[3] = {0, 2, 1};
    for (int s = 0; s < subSteps; ++s) {
        for (int axis : axes) {
            const float d = step[axis];
            if (d == 0.0f || blocked[axis]) {
                continue;
            }
            centre[axis] += d;
            for (size_t i = 0; i < colliders.size(); ++i) {
                const AABB& c = colliders[i];
                if (!AABB::fromCentre(centre, halfExtents).intersects(c)) {
                    continue;
                }
                if (d > 0.0f) {
                    centre[axis] = c.min[axis] - halfExtents[axis] - kSkin;
                } else {
                    centre[axis] = c.max[axis] + halfExtents[axis] + kSkin;
                }
                velocity[axis] = 0.0f;
                blocked[axis] = true; // stop moving along this axis for the rest of the step

                if (axis == 1) {
                    if (d < 0.0f) {
                        result.grounded = true;
                        result.groundIndex = static_cast<int>(i);
                    } else {
                        result.hitCeiling = true;
                    }
                } else {
                    result.hitWall = true;
                }
            }
        }
    }
    return result;
}

} // This part of the code is for the namespace sr
