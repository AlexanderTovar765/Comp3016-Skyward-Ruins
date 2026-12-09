#include "game/RunState.h"

#include <algorithm>

namespace sr {

void RunState::newRun(int startLevel) {
    m_lives = kStartLives;
    m_score = 0;
    m_level = std::max(startLevel, 1);
}

bool RunState::loseLife() {
    if (m_lives > 0) {
        --m_lives;
    }
    return m_lives == 0;
}

bool RunState::gainLife() {
    if (m_lives >= kMaxLives) {
        return false;
    }
    ++m_lives;
    return true;
}

void RunState::levelCleared() {
    ++m_score;
    ++m_level;
    m_best = std::max(m_best, m_score);
}

} // namespace sr
