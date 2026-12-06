#pragma once
#include <cstdint>

namespace sr {

class UiRenderer;

// Everything the in-game HUD shows, filled in by App each frame.
struct HudState {
    int crystalsCollected = 0;
    int crystalsTotal = 0;
    float elapsedSeconds = 0.0f;
    int falls = 0;
    uint32_t seed = 1;
    bool portalOpen = false;
    bool won = false;
    float lockedMessage = 0.0f; // seconds left to show "collect every crystal first"
    bool muted = false;
};

// The in-game overlay: crystal counter, timer, falls, portal status, and the
// level-complete screen. Drawn with UiRenderer and the pixel font.
namespace hud {

void draw(UiRenderer& ui, const HudState& state, float time);

} // namespace hud
} // namespace sr
