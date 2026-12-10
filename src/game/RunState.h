#pragma once

namespace sr {

// One attempt at the game, added after playtest round 1: the player has a few lives,
// loses one for each fall, and scores one point for every level cleared. Losing the
// last life ends the run (game over). Contains no rendering or input code, so it is
// unit-tested directly.
class RunState {
public:
    static constexpr int kStartLives = 3;
    static constexpr int kMaxLives = 9; // extra-life hearts can't take you past this (HUD shows "& X9" above 5)

    // Starts a fresh run: full lives, score 0, level 1. The best score is kept.
    void newRun(int startLevel = 1);

    // Takes away a life. Returns true if that was the last one (game over).
    bool loseLife();
    // Adds a life (an extra-life heart). Returns false if already at the maximum.
    bool gainLife();
    // The current level has been completed: score goes up and the next level begins.
    void levelCleared();

    int lives() const { return m_lives; }
    int score() const { return m_score; }            // levels cleared in this run
    int best() const { return m_best; }              // best score since the game started
    int levelNumber() const { return m_level; }      // the level being played (1, 2, 3...)
    bool isOver() const { return m_lives <= 0; }

private:
    int m_lives = kStartLives;
    int m_score = 0;
    int m_best = 0;
    int m_level = 1;
};

} // namespace sr
