#include "game/Physics.h"

#include <cmath>

namespace sr {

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

} // This part of the code is for the namespace sr
