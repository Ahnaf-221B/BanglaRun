#include "Leaderboard.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
// In the browser there is no writable file next to the executable, so the
// same "name,score" text is kept in the player's localStorage instead
// (it survives page reloads). Storage can be blocked in some embedded
// iframes; then the leaderboard just lasts for the session.
EM_JS(char*, wc_storage_get, (const char* key), {
    var s = "";
    try { s = window.localStorage.getItem(UTF8ToString(key)) || ""; } catch (e) {}
    var len = lengthBytesUTF8(s) + 1;
    var p = _malloc(len);
    stringToUTF8(s, p, len);
    return p;
});
EM_JS(void, wc_storage_set, (const char* key, const char* value), {
    try { window.localStorage.setItem(UTF8ToString(key), UTF8ToString(value)); } catch (e) {}
});
#endif

Leaderboard::Leaderboard(const std::string& filePath) : path(filePath) {
    load();
}

void Leaderboard::load() {
    list.clear();
#ifdef __EMSCRIPTEN__
    char* raw = wc_storage_get(("templedash3d:" + path).c_str());
    std::istringstream in(raw ? raw : "");
    free(raw);
#else
    std::ifstream in(path);
    if (!in.is_open()) return;
#endif
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string name;
        int score;
        if (std::getline(iss, name, ',') && (iss >> score)) {
            list.push_back({ name, score });
        }
    }
    sortAndTrim();
}

void Leaderboard::save() const {
#ifdef __EMSCRIPTEN__
    std::ostringstream out;
#else
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return;
#endif
    for (const auto& e : list) {
        out << e.name << "," << e.score << "\n";
    }
#ifdef __EMSCRIPTEN__
    wc_storage_set(("templedash3d:" + path).c_str(), out.str().c_str());
#endif
}

bool Leaderboard::qualifies(int score) const {
    if (list.size() < MAX_ENTRIES) return true;
    return score > list.back().score;
}

void Leaderboard::addScore(const std::string& name, int score) {
    list.push_back({ name, score });
    sortAndTrim();
    save();
}

void Leaderboard::sortAndTrim() {
    std::sort(list.begin(), list.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
    });
    if (list.size() > MAX_ENTRIES) list.resize(MAX_ENTRIES);
}
