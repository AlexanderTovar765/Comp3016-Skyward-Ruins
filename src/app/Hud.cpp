#include "app/Hud.h"
#include "gfx/UiRenderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace sr::hud {

namespace {

using Align = UiRenderer::Align;

const glm::vec4 kWhite(1.0f, 1.0f, 1.0f, 1.0f);
const glm::vec4 kSoft(0.85f, 0.90f, 1.0f, 0.9f);
const glm::vec4 kCrystal(0.35f, 0.95f, 1.0f, 1.0f);
const glm::vec4 kGold(1.0f, 0.82f, 0.35f, 1.0f);
const glm::vec4 kPortal(0.78f, 0.60f, 1.0f, 1.0f);
const glm::vec4 kWarning(1.0f, 0.45f, 0.40f, 1.0f);
const glm::vec4 kPanel(0.0f, 0.0f, 0.0f, 0.35f);

// "m:ss.t", e.g. 1:07.3
std::string formatTime(float seconds) {
    const int tenths = static_cast<int>(seconds * 10.0f);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d:%02d.%d", tenths / 600, (tenths / 10) % 60, tenths % 10);
    return buf;
}

glm::vec4 withAlpha(const glm::vec4& c, float a) { return {c.r, c.g, c.b, a}; }

} // namespace

void draw(UiRenderer& ui, const HudState& s, float time) {
    const glm::vec2 screen = ui.screenSize();
    const float k = std::min(screen.y / 720.0f, screen.x / 1100.0f); // scale with the window
    const float margin = 16.0f * k;
    const float pulse = 0.5f + 0.5f * std::sin(time * 5.0f);

    // Crystals (top-left): a diamond per crystal, bright when collected.
    const float icon = 4.0f * k;                 // font pixel size: icons are 20x28 at 720p
    const float iconStep = 6.0f * icon;
    const float top = screen.y - margin - 7.0f * icon;
    ui.rect(margin - 8.0f * k, top - 8.0f * k, iconStep * static_cast<float>(s.crystalsTotal) + 10.0f * k,
            7.0f * icon + 16.0f * k, kPanel);
    for (int i = 0; i < s.crystalsTotal; ++i) {
        const bool got = i < s.crystalsCollected;
        ui.text("*", margin + iconStep * static_cast<float>(i), top, icon,
                got ? kCrystal : glm::vec4(0.30f, 0.36f, 0.42f, 0.8f));
    }

    // Time and falls (top-right).
    const std::string clock = formatTime(s.elapsedSeconds);
    const float right = screen.x - margin;
    ui.rect(right - 190.0f * k, screen.y - margin - 70.0f * k, 198.0f * k, 78.0f * k, kPanel);
    ui.shadowedText(clock, right, screen.y - margin - 28.0f * k, 4.0f * k, kWhite, Align::Right);
    ui.shadowedText("FALLS " + std::to_string(s.falls), right, screen.y - margin - 60.0f * k, 2.5f * k,
                    s.falls > 0 ? kWarning : kSoft, Align::Right);

    // Portal status (top-centre) once it opens.
    if (s.portalOpen && !s.won) {
        ui.shadowedText("PORTAL OPEN!", screen.x * 0.5f, screen.y - margin - 24.0f * k, 3.5f * k,
                        withAlpha(kPortal, 0.6f + 0.4f * pulse), Align::Centre);
    }

    // Seed and hints (bottom-left).
    ui.text("SEED " + std::to_string(s.seed) + "   ESC: MENU   M: " + (s.muted ? "UNMUTE" : "MUTE"),
            margin, margin, 2.0f * k, withAlpha(kWhite, 0.65f));

    // Touched the portal too early.
    if (s.lockedMessage > 0.0f && !s.won) {
        const float a = std::min(1.0f, s.lockedMessage); // fades out over the last second
        ui.shadowedText("COLLECT EVERY CRYSTAL TO OPEN THE PORTAL", screen.x * 0.5f, screen.y * 0.22f,
                        3.0f * k, withAlpha(kWarning, a), Align::Centre);
    }

    // Level complete.
    if (s.won) {
        ui.rect(0.0f, 0.0f, screen.x, screen.y, glm::vec4(0.02f, 0.04f, 0.12f, 0.6f));
        ui.shadowedText("LEVEL COMPLETE", screen.x * 0.5f, screen.y * 0.58f, 8.0f * k, kGold, Align::Centre);
        ui.shadowedText("TIME " + clock + "     FALLS " + std::to_string(s.falls), screen.x * 0.5f,
                        screen.y * 0.46f, 4.0f * k, kWhite, Align::Centre);
        ui.shadowedText("PRESS ENTER FOR THE NEXT LEVEL", screen.x * 0.5f, screen.y * 0.30f, 3.5f * k,
                        withAlpha(kGold, 0.35f + 0.65f * pulse), Align::Centre);
    }
}

} // namespace sr::hud
