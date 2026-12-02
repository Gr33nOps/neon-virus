#include "Food.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace nv {

namespace {

bool pickRandomFreeCell(const Snake& snake, sf::Vector2f avoidPos, sf::Vector2f& outPos) {
    std::vector<sf::Vector2f> freeCells;
    freeCells.reserve(MAX_CELLS);

    for (int col = 0; col < GRID_COLS; ++col) {
        for (int row = 0; row < GRID_ROWS; ++row) {
            sf::Vector2f candidate(
                static_cast<float>(PLAY_MIN_X + col * BLOCK_SIZE),
                static_cast<float>(PLAY_MIN_Y + row * BLOCK_SIZE)
            );
            if (candidate == avoidPos) continue;
            if (!snake.occupies(candidate)) {
                freeCells.push_back(candidate);
            }
        }
    }

    if (freeCells.empty()) return false;
    outPos = freeCells[static_cast<size_t>(std::rand()) % freeCells.size()];
    return true;
}

} // namespace

EnergyFood::EnergyFood()
    : position(-100.0f, -100.0f), active(false) {}

bool EnergyFood::spawn(const Snake& snake, sf::Vector2f avoidPos) {
    sf::Vector2f chosen;
    if (!pickRandomFreeCell(snake, avoidPos, chosen)) {
        active = false;
        return false;
    }
    position = chosen;
    active = true;
    return true;
}

void EnergyFood::draw(sf::RenderWindow& window, const AssetManager& assets, float animTime) const {
    if (!active) return;

    int frame = static_cast<int>(animTime * 8.0f) % 4;
    sf::Sprite sp = makeCenteredSprite(assets.foodEnergy[frame], 24.0f);
    sp.setPosition(position.x + BLOCK_SIZE * 0.5f, position.y + BLOCK_SIZE * 0.5f);
    window.draw(sp);
}

MutatingDNA::MutatingDNA()
    : position(-100.0f, -100.0f), active(false), timeRemaining(0.0f) {}

bool MutatingDNA::spawn(const Snake& snake, sf::Vector2f avoidPos) {
    sf::Vector2f chosen;
    if (!pickRandomFreeCell(snake, avoidPos, chosen)) {
        deactivate();
        return false;
    }
    position = chosen;
    active = true;
    timeRemaining = DNA_LIFETIME_SEC;
    return true;
}

void MutatingDNA::update(float dt) {
    if (!active) return;
    timeRemaining -= dt;
    if (timeRemaining <= 0.0f) deactivate();
}

void MutatingDNA::deactivate() {
    active = false;
    timeRemaining = 0.0f;
    position = sf::Vector2f(-100.0f, -100.0f);
}

float MutatingDNA::getTimeRatio() const {
    if (!active) return 0.0f;
    return std::max(0.0f, timeRemaining / DNA_LIFETIME_SEC);
}

void MutatingDNA::draw(sf::RenderWindow& window, const AssetManager& assets, float animTime) const {
    if (!active) return;
    if (timeRemaining < 2.0f && static_cast<int>(animTime * 12.0f) % 2 == 0) return;

    int frame = static_cast<int>(animTime * 7.0f) % 4;
    sf::Sprite sp = makeCenteredSprite(assets.foodDna[frame], 26.0f);
    sp.setPosition(position.x + BLOCK_SIZE * 0.5f, position.y + BLOCK_SIZE * 0.5f);
    window.draw(sp);
}

} // namespace nv
