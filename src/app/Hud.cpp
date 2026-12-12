#include "app/Hud.h"
#include "gfx/UiRenderer.h"
#include "util/PixelFont.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace sr::hud {

namespace {

using Align = UiRenderer::Align;

// Cosy pass: cream text and warm, rounded panels instead of white text on black boxes.
const glm::vec4 kWhite(1.0f, 0.96f, 0.88f, 1.0f);
const glm::vec4 kSoft(0.96f, 0.90f, 0.80f, 0.92f);
const glm::vec4 kCrystal(1.0f, 0.82f, 0.45f, 1.0f); // light particles (warm gold since the Lightkeeper update)
const glm::vec4 kGold(1.0f, 0.82f, 0.35f, 1.0f);
const glm::vec4 kWarning(1.0f, 0.45f, 0.40f, 1.0f);
const glm::vec4 kPanel(0.16f, 0.10f, 0.09f, 0.55f);
const glm::vec4 kHeart(1.0f, 0.70f, 0.32f, 1.0f); // lives: little lanterns, warm orange
const glm::vec4 kGood(0.55f, 1.0f, 0.55f, 1.0f);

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
    ui.roundRect(margin - 8.0f * k, top - 8.0f * k, iconStep * static_cast<float>(s.crystalsTotal) + 10.0f * k,
                 7.0f * icon + 16.0f * k, 12.0f * k, kPanel);
    for (int i = 0; i < s.crystalsTotal; ++i) {
        const bool got = i < s.crystalsCollected;
        ui.text("*", margin + iconStep * static_cast<float>(i), top, icon,
                got ? kCrystal : glm::vec4(0.30f, 0.36f, 0.42f, 0.8f));
    }

    // Lives, time, level and score (top-right).
    const std::string clock = formatTime(s.elapsedSeconds);
    const float right = screen.x - margin;
    // Up to 5 lives are shown as little lanterns; more than that as one lantern and a count ("% X7"),
    // so the panel never grows off the screen.
    std::string hearts;
    if (s.lives <= 5) {
        for (int i = 0; i < s.lives; ++i) {
            hearts += i == 0 ? "%" : " %";
        }
    } else {
        hearts = "% X" + std::to_string(s.lives);
    }
    const std::string levelLine = "LEVEL " + std::to_string(s.level) + "   SCORE " + std::to_string(s.score);
    // The panel is sized to fit its widest line (measured with the pixel font), plus padding,
    // so long level and score numbers stay inside it.
    const float heartsW = static_cast<float>(pixelfont::textWidth(hearts)) * 4.0f * k;
    const float clockW = static_cast<float>(pixelfont::textWidth(clock)) * 4.0f * k;
    const float levelW = static_cast<float>(pixelfont::textWidth(levelLine)) * 2.5f * k;
    const float pad = 14.0f * k;
    const float panelW = std::max({heartsW, clockW, levelW, 200.0f * k}) + 2.0f * pad;
    const float panelH = 128.0f * k;
    ui.roundRect(right + pad * 0.6f - panelW, screen.y - margin - panelH + pad, panelW, panelH, 14.0f * k, kPanel);
    const bool lastLife = s.lives == 1 && !s.gameOver;
    ui.shadowedText(hearts, right, screen.y - margin - 28.0f * k, 4.0f * k,
                    lastLife ? withAlpha(kHeart, 0.4f + 0.6f * pulse) : kHeart, Align::Right);
    ui.shadowedText(clock, right, screen.y - margin - 66.0f * k, 4.0f * k, kWhite, Align::Right);
    ui.shadowedText(levelLine, right, screen.y - margin - 98.0f * k, 2.5f * k, kSoft, Align::Right);

    // The lighthouse's fuel (top-centre): a bar that drains while you play. Under a quarter
    // it turns red and flashes. Hidden once the light is delivered.
    // Cosy pass: drawn as a candle lying on its side that burns down from the right, with a
    // little flame on the end that flickers. Under a quarter the wax blushes and pulses.
    if (!s.won && !s.igniting && !s.gameOver) {
        const float barW = 300.0f * k, barH = 16.0f * k;
        const float bx = screen.x * 0.5f - barW * 0.5f;
        const float by = screen.y - margin - 44.0f * k;
        const float f = std::clamp(s.lighthouseFuel, 0.0f, 1.0f);
        const bool low = f < 0.25f;
        ui.roundRect(bx - 16.0f * k, by - 30.0f * k, barW + 52.0f * k, barH + 58.0f * k, 14.0f * k, kPanel);
        ui.roundRect(bx, by, barW, barH, barH * 0.5f, glm::vec4(0.10f, 0.07f, 0.06f, 0.7f)); // where the wax was
        const glm::vec4 wax = low ? glm::mix(glm::vec4(1.0f, 0.93f, 0.80f, 1.0f), glm::vec4(1.0f, 0.55f, 0.45f, 1.0f), pulse)
                                  : glm::vec4(1.0f, 0.93f, 0.80f, 1.0f);
        const float waxW = std::max(barW * f, barH);
        ui.roundRect(bx, by, waxW, barH, barH * 0.5f, wax);
        const float wickX = bx + waxW - 2.0f * k;
        ui.rect(wickX - 1.5f * k, by + barH * 0.5f - 1.0f * k, 3.0f * k, 8.0f * k, glm::vec4(0.15f, 0.10f, 0.08f, 1.0f));
        const float flick = 1.0f + 0.15f * std::sin(time * 13.0f) * std::sin(time * 7.3f);
        const float fw = 14.0f * k * flick, fh = 22.0f * k * flick;
        ui.roundRect(wickX - fw * 0.5f, by + barH * 0.5f + 4.0f * k, fw, fh, fw * 0.5f, glm::vec4(1.0f, 0.55f, 0.18f, 0.9f));
        ui.roundRect(wickX - fw * 0.25f, by + barH * 0.5f + 6.0f * k, fw * 0.5f, fh * 0.55f, fw * 0.25f,
                     glm::vec4(1.0f, 0.95f, 0.65f, 1.0f));
        ui.text("LIGHTHOUSE", screen.x * 0.5f, by - 22.0f * k, 2.0f * k, low ? withAlpha(kHeart, 0.5f + 0.5f * pulse) : kSoft,
                Align::Centre);
    }

    // All the light gathered: where to take it.
    if (s.portalOpen && !s.won && !s.igniting) {
        ui.shadowedText("CARRY THE LIGHT TO THE LIGHTHOUSE", screen.x * 0.5f, screen.y - margin - 92.0f * k,
                        3.0f * k, withAlpha(kCrystal, 0.6f + 0.4f * pulse), Align::Centre);
    }

    // Seed and hints (bottom-left).
    ui.text("SEED " + std::to_string(s.seed) + "   ESC: MENU   M: " + (s.muted ? "UNMUTE" : "MUTE"),
            margin, margin, 2.0f * k, withAlpha(kWhite, 0.65f));

    // Level banner at the start of a level (and what's new). Fades out over its last second.
    if (s.bannerTime > 0.0f && !s.won && !s.gameOver) {
        const float a = std::min(1.0f, s.bannerTime);
        ui.shadowedText(s.bannerTitle, screen.x * 0.5f, screen.y * 0.72f, 4.5f * k, withAlpha(kGold, a), Align::Centre);
        if (!s.bannerText.empty()) {
            ui.shadowedText(s.bannerText, screen.x * 0.5f, screen.y * 0.72f - 44.0f * k, 3.0f * k,
                            withAlpha(kWhite, a), Align::Centre);
        }
    }

    // Short messages: extra life, lives left.
    if (s.messageTime > 0.0f && !s.won && !s.gameOver) {
        const float a = std::min(1.0f, s.messageTime * 2.0f);
        ui.shadowedText(s.message, screen.x * 0.5f, screen.y * 0.34f, 5.0f * k,
                        withAlpha(s.messageGood ? kGood : kHeart, a), Align::Centre);
    }

    // Touched the portal too early.
    if (s.lockedMessage > 0.0f && !s.won) {
        const float a = std::min(1.0f, s.lockedMessage); // fades out over the last second
        ui.shadowedText("THE LIGHTHOUSE NEEDS A LITTLE MORE LIGHT", screen.x * 0.5f, screen.y * 0.22f,
                        3.0f * k, withAlpha(kWarning, a), Align::Centre);
    }

    // Level complete.
    if (s.won) {
        ui.rect(0.0f, 0.0f, screen.x, screen.y, glm::vec4(0.12f, 0.06f, 0.02f, 0.45f));
        ui.shadowedText("LIGHTHOUSE " + std::to_string(s.level) + " RELIT", screen.x * 0.5f, screen.y * 0.62f,
                        7.0f * k, kGold, Align::Centre);
        ui.shadowedText(s.relitLine, screen.x * 0.5f, screen.y * 0.53f, 3.0f * k, kWhite, Align::Centre);
        ui.shadowedText("TIME " + clock + "     FALLS " + std::to_string(s.falls), screen.x * 0.5f,
                        screen.y * 0.44f, 3.5f * k, kSoft, Align::Centre);
        ui.shadowedText("LIGHTHOUSES RELIT " + std::to_string(s.score), screen.x * 0.5f, screen.y * 0.37f, 4.0f * k,
                        kCrystal, Align::Centre);
        ui.shadowedText("PRESS ENTER FOR THE NEXT LIGHTHOUSE", screen.x * 0.5f, screen.y * 0.26f,
                        3.5f * k, withAlpha(kGold, 0.35f + 0.65f * pulse), Align::Centre);
    }

    // Game over: the last life is gone. The score is the number of levels cleared.
    if (s.gameOver) {
        ui.rect(0.0f, 0.0f, screen.x, screen.y, glm::vec4(0.10f, 0.06f, 0.12f, 0.62f)); // a soft dusky blanket
        const float cx = screen.x * 0.5f;
        ui.shadowedText("GOODNIGHT", cx, screen.y * 0.80f, 8.0f * k, kGold, Align::Centre);
        ui.shadowedText("THE LIGHTS REST FOR TONIGHT", cx, screen.y * 0.73f, 3.0f * k, kSoft, Align::Centre);
        ui.shadowedText("LIGHTHOUSES RELIT " + std::to_string(s.score), cx, screen.y * 0.66f, 4.5f * k, kWhite,
                        Align::Centre);

        if (s.enteringName) {
            // A new high score: type three initials.
            ui.shadowedText("NEW HIGH SCORE!", cx, screen.y * 0.58f, 5.0f * k, withAlpha(kGold, 0.5f + 0.5f * pulse),
                            Align::Centre);
            ui.shadowedText("TYPE YOUR INITIALS", cx, screen.y * 0.50f, 3.0f * k, kSoft, Align::Centre);
            const float box = 62.0f * k, gap = 18.0f * k;
            const float x0 = cx - (3.0f * box + 2.0f * gap) * 0.5f;
            const float y0 = screen.y * 0.33f;
            for (int i = 0; i < HighScoreTable::kInitialsLength; ++i) {
                const float x = x0 + static_cast<float>(i) * (box + gap);
                const bool current = i == static_cast<int>(s.nameEntry.size());
                ui.roundRect(x, y0, box, box * 1.2f, 10.0f * k, glm::vec4(0.16f, 0.10f, 0.09f, 0.6f));
                ui.rect(x, y0, box, 5.0f * k, current ? withAlpha(kGold, pulse) : kSoft); // underline / cursor
                if (i < static_cast<int>(s.nameEntry.size())) {
                    ui.shadowedText(std::string(1, s.nameEntry[static_cast<size_t>(i)]), x + box * 0.5f,
                                    y0 + box * 0.32f, 7.0f * k, kWhite, Align::Centre);
                }
            }
            const bool ready = static_cast<int>(s.nameEntry.size()) == HighScoreTable::kInitialsLength;
            ui.shadowedText(ready ? "PRESS ENTER TO SAVE" : "A-Z OR 0-9   BACKSPACE TO FIX", cx, screen.y * 0.22f,
                            3.0f * k, ready ? withAlpha(kGold, 0.35f + 0.65f * pulse) : kSoft, Align::Centre);
        } else {
            // The table, top 5 (plus the score just saved, if it landed lower down).
            ui.shadowedText("HIGH SCORES", cx, screen.y * 0.59f, 4.0f * k, kGold, Align::Centre);
            const float rowH = 34.0f * k;
            float y = screen.y * 0.59f - 50.0f * k;
            const auto row = [&](int rank) {
                const HighScoreTable::Entry& e = s.highScores[static_cast<size_t>(rank)];
                const bool mine = rank == s.newRank;
                const glm::vec4 c = mine ? withAlpha(kGold, 0.55f + 0.45f * pulse) : kWhite;
                ui.shadowedText(std::to_string(rank + 1) + ".", cx - 120.0f * k, y, 3.5f * k, c, Align::Right);
                ui.shadowedText(e.initials, cx - 90.0f * k, y, 3.5f * k, c);
                ui.shadowedText(std::to_string(e.score), cx + 130.0f * k, y, 3.5f * k, c, Align::Right);
                y -= rowH;
            };
            const int shown = std::min(5, static_cast<int>(s.highScores.size()));
            for (int i = 0; i < shown; ++i) {
                row(i);
            }
            if (s.newRank >= shown) {
                row(s.newRank);
            }
            if (s.highScores.empty()) {
                ui.shadowedText("CLEAR A LEVEL TO GET ON THE TABLE", cx, y, 3.0f * k, kSoft, Align::Centre);
            }
            ui.shadowedText("PRESS ENTER TO PLAY AGAIN", cx, screen.y * 0.16f, 3.5f * k,
                            withAlpha(kGold, 0.35f + 0.65f * pulse), Align::Centre);
            ui.shadowedText("ESC FOR THE TITLE SCREEN", cx, screen.y * 0.10f, 2.5f * k, kSoft, Align::Centre);
        }
    }
}

} // namespace sr::hud
