#pragma once

#include "Assets.h"
#include "Config.h"
#include <SFML/Graphics.hpp>
#include <deque>
#include <vector>

namespace nv {

enum class StepResult {
    IDLE,
    MOVED,
    COLLIDED
};

class Snake {
public:
    Snake();

    void reset();
    bool queueDirection(sf::Vector2f newDir);
    StepResult step();
    void grow(int cells = 1);

    bool isMoving() const;
    bool occupies(sf::Vector2f gridPos) const;

    sf::Vector2f getHeadPosition() const;
    int getLength() const;
    int getScore() const;
    void addScore(int points);

    void draw(sf::RenderWindow& window, const AssetManager& assets) const;

private:
    std::vector<sf::Vector2f> segments;
    std::deque<sf::Vector2f> inputQueue;
    sf::Vector2f direction;
    sf::Vector2f facingDirection;
    int pendingGrowth;
    int score;
};

} // namespace nv
