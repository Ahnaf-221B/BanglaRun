#pragma once
#include <string>
#include <vector>

struct ScoreEntry {
    std::string name;
    int score;
};

class Leaderboard {
public:
    explicit Leaderboard(const std::string& filePath);
    void load();
    void save() const;
    void addScore(const std::string& name, int score);
    bool qualifies(int score) const; // true if score would enter top list
    const std::vector<ScoreEntry>& entries() const { return list; }

private:
    std::string path;
    std::vector<ScoreEntry> list;
    static const size_t MAX_ENTRIES = 10;
    void sortAndTrim();
};
