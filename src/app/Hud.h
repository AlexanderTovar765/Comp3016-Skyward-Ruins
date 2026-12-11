#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "game/HighScores.h"

namespace sr {

class UiRenderer;

// Everything the in-game HUD shows, filled in by App each frame.
struct HudState {
    // Run (playtest round 1): lives, level and score
    int lives = 3;
    int maxLives = 5;
    int level = 1;
    int score = 0;       // levels cleared this run
    int best = 0;
    bool gameOver = false;
    // High-score table on the game-over screen
    bool enteringName = false;            // typing initials for a new high score
    std::string nameEntry;                // letters typed so far (up to 3)
    std::vector<HighScoreTable::Entry> highScores;
    int newRank = -1;                     // where the score just saved went (0 = top), or -1
    // "LEVEL N" banner at the start of a level, with a line about any new platform type
    std::string bannerTitle, bannerText;
    float bannerTime = 0.0f;
    // Short notices, e.g. "+1 LIFE" or "2 LIVES LEFT"
    std::string message;
    bool messageGood = true;
    float messageTime = 0.0f;

    int crystalsCollected = 0;
    int crystalsTotal = 0;
    float elapsedSeconds = 0.0f;
    int falls = 0;
    uint32_t seed = 1;
    bool portalOpen = false;    // all the light gathered: take it to the lighthouse
    float lighthouseFuel = 1.0f; // 0..1: how much longer the lighthouse will burn
    bool igniting = false;       // the lighthouse is coming to life
    std::string relitLine;       // the story line for the level-complete screen
    bool won = false;
    float lockedMessage = 0.0f; // seconds left to show "collect every crystal first"
    bool muted = false;
};

// The in-game overlay: crystal counter, lives, timer, level and score, portal status,
// banners and messages, and the level-complete and game-over screens. Drawn with
// UiRenderer and the pixel font.
namespace hud {

void draw(UiRenderer& ui, const HudState& state, float time);

} // namespace hud
} // namespace sr
