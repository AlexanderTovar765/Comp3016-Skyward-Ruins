#pragma once
#include "game/AABB.h"

#include <vector>

namespace sr {

// This part of the code is for the single source of truth for movement constants. The LevelGenerator uses it to
// size every gap from the real jump arc, so generated levels are always jumpable.
// The Player controller uses the same numbers, so what the generator plans is what the player can do.
struct JumpPhysics {
    float gravity = 28.0f;      // This part of the code is for the units/s^2, applied downwards
    float jumpSpeed = 11.0f;    // This part of the code is for the initial upward speed of a normal jump
    float bounceSpeed = 19.0f;  // This part of the code is for the upward speed given by a bounce pad
    float runSpeed = 7.0f;      // This part of the code is for the maximum horizontal speed
    float maxFallSpeed = 35.0f; // This part of the code is for the terminal velocity

    // This part of the code is for the highest point reached (relative to take-off) for a given launch speed.
    float apexHeight(float launchSpeed) const {
        return (launchSpeed * launchSpeed) / (2.0f * gravity);
    }

    // This part of the code is for the furthest horizontal distance that can be covered while landing `dy`
    // This part of the code is for the units above (positive) or below (negative) the take-off height.
    // This part of the code is for the returns 0 if that height cannot be reached at all.
    float maxHorizontalReach(float dy, float launchSpeed) const;
};

struct CollisionResult {
    bool grounded = false;   // landed on top of something this step
    bool hitCeiling = false;
    bool hitWall = false;
    int groundIndex = -1;    // index of the collider stood on, -1 if none
};

// Pushes a box out of any colliders it currently overlaps (e.g. when a moving
// platform slides into it). Resolves along the axis of least penetration.
void resolvePenetration(glm::vec3& centre, const glm::vec3& halfExtents,
                        const std::vector<AABB>& colliders);

// Moves a box by `displacement` through static colliders, resolving one axis at
// a time (X, then Z, then Y). Velocity components are zeroed on impact.
CollisionResult moveAndCollide(glm::vec3& centre, const glm::vec3& halfExtents,
                               glm::vec3& velocity, const glm::vec3& displacement,
                               const std::vector<AABB>& colliders);

} // This part of the code is for the namespace sr
