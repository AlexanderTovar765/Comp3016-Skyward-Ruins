#include "game/HighScores.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace sr {

bool HighScoreTable::qualifies(int score) const {
    if (score <= 0) {
        return false;
    }
    return static_cast<int>(m_entries.size()) < kMaxEntries || score > m_entries.back().score;
}

int HighScoreTable::insert(const std::string& initials, int score) {
    if (!qualifies(score)) {
        return -1;
    }
    // This part of the code is for finding the first entry with a lower score: the new one goes just before it.
    size_t pos = 0;
    while (pos < m_entries.size() && m_entries[pos].score >= score) {
        ++pos;
    }
    m_entries.insert(m_entries.begin() + static_cast<long>(pos), Entry{clean(initials), score});
    if (static_cast<int>(m_entries.size()) > kMaxEntries) {
        m_entries.pop_back();
    }
    return static_cast<int>(pos);
}

std::string HighScoreTable::clean(const std::string& text) {
    std::string out;
    for (char c : text) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalnum(u) && static_cast<int>(out.size()) < kInitialsLength) {
            out += static_cast<char>(std::toupper(u));
        }
    }
    return out;
}

bool HighScoreTable::load(const std::string& path) {
    m_entries.clear();
    std::ifstream file(path);
    if (!file) {
        return true; // This part of the code reads no file yet: nobody has set a high score
    }
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line);
        std::string initials;
        int score = 0;
        if (words >> initials >> score) {
            const std::string name = clean(initials);
            if (!name.empty() && score > 0) {
                insert(name, score);
            }
        }
    }
    return true;
}

bool HighScoreTable::save(const std::string& path) const {
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        return false;
    }
    for (const Entry& e : m_entries) {
        file << e.initials << ' ' << e.score << '\n';
    }
    return static_cast<bool>(file);
}

} // This part of the code is for the namespace sr
