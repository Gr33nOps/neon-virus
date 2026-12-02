#pragma once

#include "Assets.h"
#include "Config.h"
#include "Snake.h"
#include <SFML/Graphics.hpp>

namespace nv {

class EnergyFood {
public:
    EnergyFood();

    bool spawn(const Snake& snake, sf::Vector2f avoidPos = sf::Vector2f(-100.0f, -100.0f));
    void draw(sf::RenderWindow& window, const AssetManager& assets, float animTime) const;

    sf::Vector2f getPosition() const { return position; }
    bool isActive() const { return active; }

private:
    sf::Vector2f position;
    bool active;
};

class MutatingDNA {
public:
    MutatingDNA();

    bool spawn(const Snake& snake, sf::Vector2f avoidPos);
    void update(float dt);
    void deactivate();
    void draw(sf::RenderWindow& window, const AssetManager& assets, float animTime) const;

    bool isActive() const { return active; }
    float getTimeRatio() const;
    sf::Vector2f getPosition() const { return position; }

private:
    sf::Vector2f position;
    bool active;
    float timeRemaining;
};

} // namespace nv
