#pragma once

namespace sr {

// This part of the code is for the single source of truth for movement constants. The LevelGenerator uses it to
// size every gap from the real jump arc, so generated levels are always jumpable.
// (The player controller that uses the same numbers arrives in a later milestone.)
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

} // This part of the code is for the namespace sr
