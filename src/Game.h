#pragma once

#include "Assets.h"
#include "Config.h"
#include "Food.h"
#include "Snake.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <string>

namespace nv {

class Game {
public:
    Game();
    void run();

private:
    sf::RenderWindow window;
    AssetManager assets;
    Snake snake;
    EnergyFood food;
    MutatingDNA specialFood;
    GameState gameState;

    sf::Clock clock;
    float stepTimer;
    float animTime;
    int energyEatenCount;
    int highscore;
    bool muted;

    sf::Sound turnSound;
    sf::Sound energySound;
    sf::Sound dnaSound;
    sf::Sound dnaSpawnSound;
    sf::Sound gameOverSound;
    sf::Sound winSound;
    sf::Music bgm;

    void handleEvents();
    void handleMenuEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handlePauseEvent(const sf::Event& event);
    void handleEndScreenEvent(const sf::Event& event);

    void update();
    void checkFoodCollisions();
    float currentStepDelay() const;
    void resetRound();

    void loadHighscore();
    void saveHighscore();
    void syncHighscore();
    void playSound(sf::Sound& sound);
    void updateMusicState();

    void render();
    void renderMenu();
    void renderGameScene();
    void drawOverlayBox(const std::string& title, sf::Color titleColor,
                        const std::string& hint, bool showScores);

    sf::Text makeText(const std::string& content, unsigned int size, sf::Color color, sf::Vector2f pos) const;
    void drawCenteredText(const std::string& content, unsigned int size, sf::Color color, sf::Vector2f center);
};

} // namespace nv
