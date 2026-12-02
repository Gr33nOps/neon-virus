#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <fstream>
#include <string>

namespace nv {

constexpr int WINDOW_WIDTH = 800;
constexpr int WINDOW_HEIGHT = 600;
constexpr int BLOCK_SIZE = 20;

// Playable grid inside the cyan border
constexpr int PLAY_MIN_X = BLOCK_SIZE;                  // 20
constexpr int PLAY_MAX_X = WINDOW_WIDTH - BLOCK_SIZE;   // 780 (exclusive)
constexpr int PLAY_MIN_Y = BLOCK_SIZE + 40;             // 60
constexpr int PLAY_MAX_Y = WINDOW_HEIGHT - BLOCK_SIZE;  // 580 (exclusive)

constexpr int GRID_COLS = (PLAY_MAX_X - PLAY_MIN_X) / BLOCK_SIZE; // 38
constexpr int GRID_ROWS = (PLAY_MAX_Y - PLAY_MIN_Y) / BLOCK_SIZE; // 26
constexpr int MAX_CELLS = GRID_COLS * GRID_ROWS;                  // 988

constexpr float BASE_STEP_DELAY = 0.115f;
constexpr float MIN_STEP_DELAY = 0.068f;
constexpr float DNA_LIFETIME_SEC = 9.0f;

constexpr int SCORE_ENERGY = 10;
constexpr int SCORE_DNA = 50;

const std::string HIGHSCORE_FILE = "highscore.txt";

const sf::Color NEON_CYAN(0, 229, 255);
const sf::Color NEON_LIME(0, 255, 153);
const sf::Color NEON_MAGENTA(255, 46, 196);
const sf::Color NEON_AMBER(255, 184, 0);

enum class GameState {
    MENU,
    PLAYING,
    PAUSE,
    GAME_OVER,
    WIN
};

inline std::string resolvePath(const std::string& relPath) {
    if (std::ifstream(relPath).good()) return relPath;
    if (std::ifstream("../" + relPath).good()) return "../" + relPath;
    if (std::ifstream("../../" + relPath).good()) return "../../" + relPath;
    return relPath;
}

inline std::string resolveDataPath(const std::string& filename) {
    if (std::ifstream("assets/sprites/bg_cyber_lab.png").good()) return filename;
    if (std::ifstream("../assets/sprites/bg_cyber_lab.png").good()) return "../" + filename;
    if (std::ifstream("../../assets/sprites/bg_cyber_lab.png").good()) return "../../" + filename;
    return filename;
}

inline float angleFromVector(sf::Vector2f v) {
    return std::atan2(v.y, v.x) * 180.0f / 3.14159265f;
}

inline sf::Sprite makeCenteredSprite(const sf::Texture& tex, float targetSize) {
    sf::Sprite sp(tex);
    sf::Vector2u sz = tex.getSize();
    if (sz.x > 0 && sz.y > 0) {
        sp.setOrigin(sz.x * 0.5f, sz.y * 0.5f);
        sp.setScale(targetSize / static_cast<float>(sz.x),
                    targetSize / static_cast<float>(sz.y));
    }
    return sp;
}

} // namespace nv
