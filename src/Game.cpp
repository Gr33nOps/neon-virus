#include "Game.h"
#include <algorithm>
#include <fstream>

namespace nv {

Game::Game()
    : window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT),
             "Neon Virus",
             sf::Style::Titlebar | sf::Style::Close),
      gameState(GameState::MENU),
      stepTimer(0.0f),
      animTime(0.0f),
      energyEatenCount(0),
      highscore(0),
      muted(false) {
    window.setFramerateLimit(60);

    assets.loadAll();

    turnSound.setBuffer(assets.turnBuffer);
    turnSound.setVolume(45.0f);
    energySound.setBuffer(assets.energyBuffer);
    energySound.setVolume(75.0f);
    dnaSound.setBuffer(assets.dnaBuffer);
    dnaSound.setVolume(82.0f);
    dnaSpawnSound.setBuffer(assets.dnaSpawnBuffer);
    dnaSpawnSound.setVolume(60.0f);
    gameOverSound.setBuffer(assets.gameOverBuffer);
    gameOverSound.setVolume(80.0f);
    winSound.setBuffer(assets.winBuffer);
    winSound.setVolume(80.0f);

    if (bgm.openFromFile(assets.bgmPath)) {
        bgm.setLoop(true);
        bgm.setVolume(16.0f);
        bgm.play();
    }

    loadHighscore();
    resetRound();
}

void Game::run() {
    while (window.isOpen()) {
        handleEvents();
        update();
        render();
    }
}

void Game::resetRound() {
    snake.reset();
    specialFood.deactivate();
    food.spawn(snake);
    energyEatenCount = 0;
    stepTimer = 0.0f;
    clock.restart();
}

float Game::currentStepDelay() const {
    float reduction = static_cast<float>(snake.getScore()) * 0.000045f;
    return std::max(MIN_STEP_DELAY, BASE_STEP_DELAY - reduction);
}

void Game::playSound(sf::Sound& sound) {
    if (muted) return;
    sound.play();
}

void Game::updateMusicState() {
    if (bgm.getStatus() == sf::SoundSource::Stopped) return;
    if (muted) {
        if (bgm.getStatus() == sf::SoundSource::Playing) bgm.pause();
        return;
    }
    if (bgm.getStatus() == sf::SoundSource::Paused) bgm.play();
    bgm.setVolume(gameState == GameState::PLAYING ? 32.0f : 14.0f);
}

void Game::handleEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
            return;
        }
        if (event.type == sf::Event::LostFocus && gameState == GameState::PLAYING) {
            gameState = GameState::PAUSE;
            updateMusicState();
            continue;
        }
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::M) {
            muted = !muted;
            updateMusicState();
            continue;
        }

        switch (gameState) {
        case GameState::MENU:      handleMenuEvent(event);      break;
        case GameState::PLAYING:   handlePlayingEvent(event);   break;
        case GameState::PAUSE:     handlePauseEvent(event);     break;
        case GameState::GAME_OVER:
        case GameState::WIN:       handleEndScreenEvent(event); break;
        }
    }
}

void Game::handleMenuEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;
    if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
        resetRound();
        gameState = GameState::PLAYING;
        updateMusicState();
    } else if (event.key.code == sf::Keyboard::Q || event.key.code == sf::Keyboard::Escape) {
        window.close();
    }
}

void Game::handlePlayingEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    if (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::P) {
        gameState = GameState::PAUSE;
        updateMusicState();
        return;
    }

    sf::Vector2f dir(0.0f, 0.0f);
    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W)         dir = { 0.0f, -1.0f };
    else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S)  dir = { 0.0f,  1.0f };
    else if (event.key.code == sf::Keyboard::Left || event.key.code == sf::Keyboard::A)  dir = { -1.0f, 0.0f };
    else if (event.key.code == sf::Keyboard::Right || event.key.code == sf::Keyboard::D) dir = {  1.0f, 0.0f };
    else return;

    bool wasIdle = !snake.isMoving();
    if (snake.queueDirection(dir)) {
        playSound(turnSound);
        if (wasIdle) stepTimer = currentStepDelay();
    }
}

void Game::handlePauseEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;
    if (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::P) {
        clock.restart();
        gameState = GameState::PLAYING;
        updateMusicState();
    } else if (event.key.code == sf::Keyboard::Space) {
        resetRound();
        gameState = GameState::MENU;
        updateMusicState();
    }
}

void Game::handleEndScreenEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;
    if (event.key.code == sf::Keyboard::Enter) {
        resetRound();
        gameState = GameState::PLAYING;
        updateMusicState();
    } else if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Escape) {
        resetRound();
        gameState = GameState::MENU;
        updateMusicState();
    }
}

void Game::update() {
    float dt = clock.restart().asSeconds();
    if (dt > 0.15f) dt = 0.15f;
    animTime += dt;

    if (gameState != GameState::PLAYING) return;

    specialFood.update(dt);
    stepTimer += dt;

    float delay = currentStepDelay();
    if (stepTimer >= delay) {
        stepTimer -= delay;
        StepResult res = snake.step();
        if (res == StepResult::COLLIDED) {
            syncHighscore();
            playSound(gameOverSound);
            gameState = GameState::GAME_OVER;
            updateMusicState();
        } else if (res == StepResult::MOVED) {
            checkFoodCollisions();
        }
    }
}

void Game::checkFoodCollisions() {
    sf::Vector2f headPos = snake.getHeadPosition();

    if (food.isActive() && headPos == food.getPosition()) {
        snake.grow(1);
        snake.addScore(SCORE_ENERGY);
        syncHighscore();
        energyEatenCount++;
        playSound(energySound);

        if (!food.spawn(snake, specialFood.getPosition())) {
            syncHighscore();
            playSound(winSound);
            gameState = GameState::WIN;
            updateMusicState();
            return;
        }

        if (!specialFood.isActive() &&
            (energyEatenCount == 2 || (energyEatenCount > 2 && (energyEatenCount - 2) % 4 == 0))) {
            if (specialFood.spawn(snake, food.getPosition())) {
                playSound(dnaSpawnSound);
            }
        }
    }

    if (specialFood.isActive() && headPos == specialFood.getPosition()) {
        snake.grow(2);
        snake.addScore(SCORE_DNA);
        syncHighscore();
        specialFood.deactivate();
        playSound(dnaSound);
    }

    if (snake.getLength() >= MAX_CELLS) {
        syncHighscore();
        playSound(winSound);
        gameState = GameState::WIN;
        updateMusicState();
    }
}

void Game::loadHighscore() {
    std::ifstream infile(resolveDataPath(HIGHSCORE_FILE));
    if (infile.is_open()) infile >> highscore;
    else highscore = 0;
}

void Game::saveHighscore() {
    std::ofstream outfile(resolveDataPath(HIGHSCORE_FILE));
    if (outfile.is_open()) outfile << highscore;
}

void Game::syncHighscore() {
    if (snake.getScore() > highscore) {
        highscore = snake.getScore();
        saveHighscore();
    }
}

sf::Text Game::makeText(const std::string& content, unsigned int size, sf::Color color, sf::Vector2f pos) const {
    sf::Text t;
    t.setFont(assets.font);
    t.setString(content);
    t.setCharacterSize(size);
    t.setFillColor(color);
    t.setPosition(pos);
    return t;
}

void Game::drawCenteredText(const std::string& content, unsigned int size, sf::Color color, sf::Vector2f center) {
    sf::Text t = makeText(content, size, color, center);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
    window.draw(t);
}

void Game::renderMenu() {
    window.draw(sf::Sprite(assets.bgMenu));
    drawCenteredText("NEON VIRUS", 88, NEON_CYAN, sf::Vector2f(400.0f, 195.0f));
    drawCenteredText("[ENTER] START", 40, NEON_LIME, sf::Vector2f(400.0f, 365.0f));
    drawCenteredText("[Q] QUIT", 34, NEON_MAGENTA, sf::Vector2f(400.0f, 435.0f));
}

void Game::renderGameScene() {
    window.draw(sf::Sprite(assets.bgCyberLab));

    food.draw(window, assets, animTime);
    specialFood.draw(window, assets, animTime);
    snake.draw(window, assets);

    window.draw(makeText("Score: " + std::to_string(snake.getScore()), 26, NEON_LIME, sf::Vector2f(24.0f, 14.0f)));

    if (specialFood.isActive()) {
        float ratio = specialFood.getTimeRatio();
        sf::RectangleShape barBg(sf::Vector2f(180.0f, 10.0f));
        barBg.setPosition(310.0f, 26.0f);
        barBg.setFillColor(sf::Color(15, 25, 45));
        window.draw(barBg);

        sf::RectangleShape barFill(sf::Vector2f(180.0f * ratio, 10.0f));
        barFill.setPosition(310.0f, 26.0f);
        barFill.setFillColor(NEON_MAGENTA);
        window.draw(barFill);
    } else {
        drawCenteredText("Best: " + std::to_string(highscore), 26, NEON_CYAN, sf::Vector2f(400.0f, 30.0f));
    }

    sf::Text pauseText = makeText("[ESC] Pause", 26, sf::Color(160, 190, 215), sf::Vector2f(776.0f, 14.0f));
    sf::FloatRect pb = pauseText.getLocalBounds();
    pauseText.setOrigin(pb.left + pb.width, 0.0f);
    window.draw(pauseText);
}

void Game::drawOverlayBox(const std::string& title, sf::Color titleColor,
                          const std::string& hint, bool showScores) {
    sf::RectangleShape veil(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    veil.setFillColor(sf::Color(4, 8, 16, 175));
    window.draw(veil);

    sf::RectangleShape box(sf::Vector2f(420.0f, showScores ? 280.0f : 190.0f));
    box.setOrigin(box.getSize().x * 0.5f, box.getSize().y * 0.5f);
    box.setPosition(400.0f, 310.0f);
    box.setFillColor(sf::Color(8, 14, 28, 240));
    box.setOutlineThickness(2.0f);
    box.setOutlineColor(NEON_CYAN);
    window.draw(box);

    drawCenteredText(title, 56, titleColor, sf::Vector2f(400.0f, showScores ? 220.0f : 265.0f));

    if (showScores) {
        drawCenteredText("Score: " + std::to_string(snake.getScore()), 32, NEON_LIME, sf::Vector2f(400.0f, 290.0f));
        drawCenteredText("Best: " + std::to_string(highscore), 32, NEON_AMBER, sf::Vector2f(400.0f, 336.0f));
        drawCenteredText(hint, 22, sf::Color(200, 225, 240), sf::Vector2f(400.0f, 405.0f));
    } else {
        drawCenteredText(hint, 24, sf::Color(200, 225, 240), sf::Vector2f(400.0f, 345.0f));
    }
}

void Game::render() {
    window.clear(sf::Color(6, 10, 20));

    switch (gameState) {
    case GameState::MENU:
        renderMenu();
        break;
    case GameState::PLAYING:
        renderGameScene();
        break;
    case GameState::PAUSE:
        renderGameScene();
        drawOverlayBox("PAUSED", NEON_AMBER, "[ESC] Resume   [Space] Menu", false);
        break;
    case GameState::WIN:
        renderGameScene();
        drawOverlayBox("YOU WIN!", NEON_LIME, "[Enter] Play Again   [Space] Menu", true);
        break;
    case GameState::GAME_OVER:
        renderGameScene();
        drawOverlayBox("GAME OVER", NEON_MAGENTA, "[Enter] Play Again   [Space] Menu", true);
        break;
    }

    window.display();
}

} // namespace nv
