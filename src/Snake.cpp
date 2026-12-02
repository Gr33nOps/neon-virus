#include "Snake.h"
#include <algorithm>

namespace nv {

Snake::Snake()
    : direction(0.0f, 0.0f),
      facingDirection(1.0f, 0.0f),
      pendingGrowth(0),
      score(0) {
    segments.reserve(MAX_CELLS + 4);
    reset();
}

void Snake::reset() {
    segments.clear();
    inputQueue.clear();
    direction = sf::Vector2f(0.0f, 0.0f);
    facingDirection = sf::Vector2f(1.0f, 0.0f);
    pendingGrowth = 0;
    score = 0;

    float startX = static_cast<float>(PLAY_MIN_X + (GRID_COLS / 2) * BLOCK_SIZE);
    float startY = static_cast<float>(PLAY_MIN_Y + (GRID_ROWS / 2) * BLOCK_SIZE);

    segments.push_back(sf::Vector2f(startX, startY));
    segments.push_back(sf::Vector2f(startX - BLOCK_SIZE, startY));
    segments.push_back(sf::Vector2f(startX - 2 * BLOCK_SIZE, startY));
}

bool Snake::queueDirection(sf::Vector2f newDir) {
    if (inputQueue.size() >= 2) return false;

    sf::Vector2f refDir = inputQueue.empty()
        ? (isMoving() ? direction : facingDirection)
        : inputQueue.back();

    if (newDir == refDir) {
        if (!isMoving() && inputQueue.empty() && newDir == facingDirection) {
            inputQueue.push_back(newDir);
            return true;
        }
        return false;
    }

    if (refDir.x == -newDir.x && refDir.y == -newDir.y) return false;

    if (inputQueue.empty() && segments.size() > 1) {
        sf::Vector2f nextHead = segments[0] + newDir * static_cast<float>(BLOCK_SIZE);
        if (nextHead == segments[1]) return false;
    }

    inputQueue.push_back(newDir);
    return true;
}

StepResult Snake::step() {
    sf::Vector2f nextDir = direction;
    if (!inputQueue.empty()) {
        nextDir = inputQueue.front();
        inputQueue.pop_front();
    }
    if (nextDir.x == 0.0f && nextDir.y == 0.0f) {
        return StepResult::IDLE;
    }

    facingDirection = nextDir;

    sf::Vector2f nextHead(
        segments[0].x + nextDir.x * static_cast<float>(BLOCK_SIZE),
        segments[0].y + nextDir.y * static_cast<float>(BLOCK_SIZE)
    );

    // Check wall bounds BEFORE moving so the head never crosses outside the border
    if (nextHead.x < PLAY_MIN_X || nextHead.x >= PLAY_MAX_X ||
        nextHead.y < PLAY_MIN_Y || nextHead.y >= PLAY_MAX_Y) {
        return StepResult::COLLIDED;
    }

    // Check self collision BEFORE moving (tail vacates if not growing on this tick)
    size_t checkCount = (pendingGrowth > 0) ? segments.size() : segments.size() - 1;
    for (size_t i = 0; i < checkCount; ++i) {
        if (segments[i] == nextHead) {
            return StepResult::COLLIDED;
        }
    }

    direction = nextDir;
    sf::Vector2f previousTail = segments.back();

    for (size_t i = segments.size() - 1; i > 0; --i) {
        segments[i] = segments[i - 1];
    }
    segments[0] = nextHead;

    if (pendingGrowth > 0 && static_cast<int>(segments.size()) < MAX_CELLS) {
        segments.push_back(previousTail);
        --pendingGrowth;
    }
    return StepResult::MOVED;
}

void Snake::grow(int cells) {
    pendingGrowth += std::max(0, cells);
}

bool Snake::isMoving() const {
    return direction.x != 0.0f || direction.y != 0.0f;
}

bool Snake::occupies(sf::Vector2f gridPos) const {
    for (const auto& seg : segments) {
        if (seg == gridPos) return true;
    }
    return false;
}

sf::Vector2f Snake::getHeadPosition() const { return segments[0]; }
int Snake::getLength() const { return static_cast<int>(segments.size()); }
int Snake::getScore() const { return score; }
void Snake::addScore(int points) { score += points; }

void Snake::draw(sf::RenderWindow& window, const AssetManager& assets) const {
    const float half = BLOCK_SIZE * 0.5f;
    const size_t len = segments.size();

    if (len > 1) {
        sf::Sprite linkSprite = makeCenteredSprite(assets.virusBodyLink, 20.0f);
        for (size_t i = 1; i < len; ++i) {
            sf::Vector2f delta = segments[i - 1] - segments[i];
            if (delta.x == 0.0f && delta.y == 0.0f) continue;
            linkSprite.setPosition((segments[i - 1] + segments[i]) * 0.5f + sf::Vector2f(half, half));
            linkSprite.setRotation(angleFromVector(delta));
            window.draw(linkSprite);
        }
    }

    sf::Sprite cellSprite = makeCenteredSprite(assets.virusBodyCell, 20.0f);
    sf::Sprite tailSprite = makeCenteredSprite(assets.virusTail, 20.0f);
    for (int i = static_cast<int>(len) - 1; i >= 1; --i) {
        sf::Vector2f center = segments[i] + sf::Vector2f(half, half);
        if (i == static_cast<int>(len) - 1) {
            tailSprite.setPosition(center);
            window.draw(tailSprite);
        } else {
            cellSprite.setPosition(center);
            window.draw(cellSprite);
        }
    }

    sf::Sprite headSprite = makeCenteredSprite(assets.virusHead, 22.0f);
    headSprite.setPosition(segments[0] + sf::Vector2f(half, half));
    headSprite.setRotation(angleFromVector(facingDirection));
    window.draw(headSprite);
}

} // namespace nv
