#pragma once
#include <array>
#include <algorithm>
#include <fstream>
#include <functional>

constexpr int HIGH_SCORE_COUNT = 10;

inline std::array<unsigned int, HIGH_SCORE_COUNT> high_scores = {0,0,0,0,0,0,0,0,0,0};

inline void save_high_scores()
{
    std::ofstream file("highscores.txt");
    if (!file.is_open()) return;
    for (int i = 0; i < HIGH_SCORE_COUNT; ++i)
        file << high_scores[i] << '\n';
}

inline void load_high_scores()
{
    std::ifstream file("highscores.txt");
    if (!file.is_open()) {
        save_high_scores(); // create zeros if missing
        return;
    }
    for (int i = 0; i < HIGH_SCORE_COUNT; ++i)
        if (!(file >> high_scores[i]))
            high_scores[i] = 0;
    file.close();
    std::sort(high_scores.begin(), high_scores.end(), std::greater<>());
}

inline int try_insert_high_score(unsigned int new_score)
{
    if (new_score <= high_scores.back()) return -1;
    high_scores.back() = new_score;
    std::sort(high_scores.begin(), high_scores.end(), std::greater<>());
    save_high_scores();
    for (int i = 0; i < HIGH_SCORE_COUNT; ++i)
        if (high_scores[i] == new_score) return i + 1;
    return -1;
}
