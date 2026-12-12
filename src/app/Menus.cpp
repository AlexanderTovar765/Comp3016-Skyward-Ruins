#include "app/Menus.h"
#include "game/Story.h"
#include "gfx/UiRenderer.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace sr::menus {

namespace {

using Align = UiRenderer::Align;

// Cosy pass: cream text, a warm accent and rounded, warm panels.
const glm::vec4 kWhite(1.0f, 0.96f, 0.88f, 1.0f);
const glm::vec4 kSoft(0.96f, 0.90f, 0.80f, 0.92f);
const glm::vec4 kAccent(1.0f, 0.70f, 0.40f, 1.0f); // warm lantern orange
const glm::vec4 kGold(1.0f, 0.82f, 0.35f, 1.0f);

// Fades between 35% and 100% opacity so "press Enter" prompts catch the eye.
glm::vec4 withAlpha(const glm::vec4& c, float a) {
    return {c.r, c.g, c.b, c.a * a};
}

glm::vec4 blink(const glm::vec4& c, float time) {
    return {c.r, c.g, c.b, 0.35f + 0.65f * (0.5f + 0.5f * std::sin(time * 4.0f))};
}

} // namespace

void drawTitle(UiRenderer& ui, float time, const std::string& topScore) {
    const glm::vec2 s = ui.screenSize();
    // Layout was designed for 1280x720; shrink it on smaller or narrower windows so nothing is cut off.
    const float k = std::min(s.y / 720.0f, s.x / 900.0f);
    const float cx = s.x * 0.5f;

    ui.rect(0.0f, 0.0f, s.x, s.y, glm::vec4(0.02f, 0.04f, 0.10f, 0.35f)); // darken the level behind

    // The title bobs gently, like the floating platforms.
    const float bob = 6.0f * k * std::sin(time * 1.5f);
    ui.shadowedText("LITTLE", cx, s.y * 0.66f + bob, 11.0f * k, kWhite, Align::Centre);
    ui.shadowedText("LANTERN", cx, s.y * 0.50f + bob, 11.0f * k, kGold, Align::Centre);
    ui.shadowedText("CARRY THE LIGHT HOME", cx, s.y * 0.42f, 3.5f * k, kSoft, Align::Centre);

    if (!topScore.empty()) {
        ui.shadowedText("HIGH SCORE  " + topScore, cx, s.y * 0.33f, 3.0f * k, kGold, Align::Centre);
    }
    ui.shadowedText("PRESS ENTER TO START", cx, s.y * 0.24f, 4.0f * k, blink(kGold, time), Align::Centre);
    ui.shadowedText("ESC TO QUIT", cx, s.y * 0.17f, 2.5f * k, kSoft, Align::Centre);

    ui.text("COMP3016  -  C++ / OPENGL 4.5", 16.0f * k, 16.0f * k, 2.0f * k, glm::vec4(1.0f, 1.0f, 1.0f, 0.6f));
}

void drawStory(UiRenderer& ui, float time) {
    // The intro card (Lightkeeper update): the story in a few lines, over the night sky.
    const glm::vec2 s = ui.screenSize();
    const float k = std::min(s.y / 720.0f, s.x / 1100.0f);
    const float cx = s.x * 0.5f;
    ui.rect(0.0f, 0.0f, s.x, s.y, glm::vec4(0.0f, 0.0f, 0.02f, 0.55f));
    const glm::vec4 warm(1.0f, 0.82f, 0.45f, 1.0f);
    const auto& lines = story::intro();
    const float line = 34.0f * k;
    float y = s.y * 0.5f + line * static_cast<float>(lines.size()) * 0.5f;
    for (size_t i = 0; i < lines.size(); ++i) {
        // The lines fade in one after another.
        const float a = std::clamp(time * 1.5f - static_cast<float>(i) * 0.35f, 0.0f, 1.0f);
        const bool last = i + 3 >= lines.size();
        ui.shadowedText(lines[i], cx, y, 3.0f * k, withAlpha(last ? warm : kSoft, a), Align::Centre);
        y -= line;
    }
    ui.shadowedText("PRESS ENTER", cx, s.y * 0.08f, 3.0f * k, blink(kGold, time), Align::Centre);
}

void drawInstructions(UiRenderer& ui, float time) {
    const glm::vec2 s = ui.screenSize();
    const float k = std::min(s.y / 720.0f, s.x / 1100.0f);
    const float cx = s.x * 0.5f;

    // Panel behind the text
    const float panelW = 1000.0f * k, panelH = 640.0f * k;
    const float left = cx - panelW * 0.5f, bottom = (s.y - panelH) * 0.5f;
    ui.rect(0.0f, 0.0f, s.x, s.y, glm::vec4(0.02f, 0.04f, 0.10f, 0.35f));
    ui.roundRect(left, bottom, panelW, panelH, 22.0f * k, glm::vec4(0.17f, 0.11f, 0.10f, 0.86f));
    ui.roundRect(left + 24.0f * k, bottom + panelH - 10.0f * k, panelW - 48.0f * k, 4.0f * k, 2.0f * k, kAccent); // accent line

    float y = bottom + panelH - 70.0f * k;
    ui.text("HOW TO PLAY", cx, y, 6.0f * k, kWhite, Align::Centre);

    const float px = 2.5f * k;          // body text size
    const float line = 30.0f * k;       // line spacing
    const float x = left + 50.0f * k;

    y -= 56.0f * k;
    ui.text("GOAL", x, y, px, kGold);
    y -= line;
    ui.text("GATHER EVERY SPARK OF LIGHT, THEN CARRY IT TO THE", x, y, px, kSoft);
    y -= line;
    ui.text("LIGHTHOUSE. IF ITS CANDLE BURNS DOWN FIRST, YOU LOSE A LANTERN.", x, y, px, kSoft);
    y -= line;
    ui.text("3 LANTERNS. A TUMBLE COSTS ONE. SCORE = LIGHTHOUSES RELIT.", x, y, px, kSoft);
    y -= line;
    ui.text("NEW PLATFORMS APPEAR AS YOU GO. SIDE PATHS HIDE SPARE LANTERNS.", x, y, px, kSoft);

    y -= line * 1.5f;
    const float controlsTop = y;
    ui.text("CONTROLS", x, y, px, kGold);
    const char* controls[][2] = {
        {"WASD / ARROWS", "MOVE"},
        {"SPACE", "JUMP (HOLD FOR HIGHER)"},
        {"MOUSE, Q / E", "TURN THE CAMERA"},
        {"SCROLL", "ZOOM"},
        {"R", "RESTART THE LEVEL"},
        {"TAB", "FREE THE MOUSE"},
        {"ESC", "BACK TO THE TITLE"},
    };
    for (const auto& c : controls) {
        y -= line;
        ui.text(c[0], x, y, px, kWhite);
        ui.text(c[1], x + 250.0f * k, y, px, kSoft);
    }

    // Colour key for platform types, down the right-hand side. The later ones
    // (added after playtest round 1) show the level they first appear on.
    struct Key { const char* label; glm::vec4 colour; };
    const Key keys[] = {
        {"START", {0.45f, 0.72f, 0.40f, 1.0f}},
        {"PLATFORM", {0.66f, 0.46f, 0.28f, 1.0f}},
        {"MOVING", {0.40f, 0.60f, 0.98f, 1.0f}},
        {"BOUNCE PAD", {1.00f, 0.58f, 0.28f, 1.0f}},
        {"LIGHTHOUSE", {0.72f, 0.55f, 0.95f, 1.0f}},
        {"CRATE      L2", {0.80f, 0.60f, 0.38f, 1.0f}},
        {"LIFT       L3", {0.38f, 0.82f, 0.72f, 1.0f}},
        {"CLOUD      L4", {0.97f, 0.90f, 1.00f, 1.0f}},
        {"FROST      L5", {0.80f, 0.92f, 1.00f, 1.0f}},
    };
    // It sits beside the controls, below the goal text, with slightly tighter lines.
    const float keyX = left + panelW - 300.0f * k;
    const float keyLine = 22.5f * k;
    float keyY = controlsTop;
    ui.text("KEY", keyX, keyY, px, kGold);
    keyY -= line;
    for (const Key& key : keys) {
        ui.roundRect(keyX, keyY - 2.0f * k, 20.0f * k, 20.0f * k, 6.0f * k, key.colour);
        ui.text(key.label, keyX + 34.0f * k, keyY, px, kSoft);
        keyY -= keyLine;
    }
    ui.text("*", keyX + 2.0f * k, keyY - 2.0f * k, 3.0f * k, glm::vec4(1.0f, 0.82f, 0.45f, 1.0f)); // light: warm gold
    ui.text("LIGHT", keyX + 34.0f * k, keyY, px, kSoft);
    keyY -= keyLine;
    ui.text("%", keyX + 2.0f * k, keyY - 2.0f * k, 3.0f * k, glm::vec4(1.0f, 0.70f, 0.32f, 1.0f));
    ui.text("SPARE LANTERN", keyX + 34.0f * k, keyY, px, kSoft);

    ui.text("PRESS ENTER TO PLAY", cx, bottom + 34.0f * k, 4.0f * k, blink(kGold, time), Align::Centre);
}

} // namespace sr::menus
