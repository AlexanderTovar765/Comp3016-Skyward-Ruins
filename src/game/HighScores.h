#pragma once
#include <string>
#include <vector>

namespace sr {

// The high-score table (added after playtest round 1): the top 10 runs, each with
// three initials and a score (levels cleared). Saved to a small text file, one
// "ABC 7" line per entry, so the scores stay after the game is closed. Contains no
// rendering or input code, so it is unit-tested directly.
class HighScoreTable {
public:
    struct Entry {
        std::string initials;
        int score = 0;
    };

    static constexpr int kMaxEntries = 10;
    static constexpr int kInitialsLength = 3;

    // Whether this score earns a place in the table (scores of 0 never do).
    bool qualifies(int score) const;

    // Adds an entry in score order. A new score that ties an old one goes below it
    // (the first to reach a score keeps the place). Returns its position (0 = top),
    // or -1 if it didn't make the table.
    int insert(const std::string& initials, int score);

    const std::vector<Entry>& entries() const { return m_entries; }
    int best() const { return m_entries.empty() ? 0 : m_entries.front().score; }

    // Reads the table from a file, skipping any malformed lines. A missing file just
    // means an empty table. Returns false only if the file exists but can't be read.
    bool load(const std::string& path);
    bool save(const std::string& path) const;

    // Turns typed text into valid initials: capital letters and digits only, at most 3.
    static std::string clean(const std::string& text);

private:
    std::vector<Entry> m_entries; // highest score first
};

} // namespace sr
