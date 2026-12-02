#pragma once

#include "Config.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

namespace nv {

struct AssetManager {
    sf::Texture virusHead;
    sf::Texture virusBodyCell;
    sf::Texture virusBodyLink;
    sf::Texture virusTail;
    sf::Texture foodEnergy[4];
    sf::Texture foodDna[4];
    sf::Texture bgCyberLab;
    sf::Texture bgMenu;

    sf::Font font;

    sf::SoundBuffer turnBuffer;
    sf::SoundBuffer energyBuffer;
    sf::SoundBuffer dnaBuffer;
    sf::SoundBuffer dnaSpawnBuffer;
    sf::SoundBuffer gameOverBuffer;
    sf::SoundBuffer winBuffer;
    std::string bgmPath;

    bool loadTexture(sf::Texture& tex, const std::string& relPath) {
        std::string full = resolvePath(relPath);
        if (!tex.loadFromFile(full)) {
            std::cerr << "Failed to load texture: " << full << std::endl;
            return false;
        }
        tex.setSmooth(true);
        return true;
    }

    void loadSound(sf::SoundBuffer& buf, const std::string& relPath) {
        std::string full = resolvePath(relPath);
        if (!buf.loadFromFile(full)) {
            std::cerr << "Failed to load audio: " << full << std::endl;
        }
    }

    bool loadAll() {
        bool ok = true;
        ok &= loadTexture(virusHead,     "assets/sprites/virus_head.png");
        ok &= loadTexture(virusBodyCell, "assets/sprites/virus_body_cell.png");
        ok &= loadTexture(virusBodyLink, "assets/sprites/virus_body_link.png");
        ok &= loadTexture(virusTail,     "assets/sprites/virus_tail.png");

        for (int i = 0; i < 4; ++i) {
            ok &= loadTexture(foodEnergy[i], "assets/sprites/food_energy_" + std::to_string(i) + ".png");
            ok &= loadTexture(foodDna[i],    "assets/sprites/food_dna_"    + std::to_string(i) + ".png");
        }

        ok &= loadTexture(bgCyberLab, "assets/sprites/bg_cyber_lab.png");
        ok &= loadTexture(bgMenu,     "assets/sprites/bg_menu.png");

        if (!font.loadFromFile(resolvePath("assets/fonts/Square.ttf"))) {
            std::cerr << "Failed to load font: assets/fonts/Square.ttf" << std::endl;
            ok = false;
        }

        loadSound(turnBuffer,     "assets/audio/sfx_turn.wav");
        loadSound(energyBuffer,   "assets/audio/sfx_energy.wav");
        loadSound(dnaBuffer,      "assets/audio/sfx_dna.wav");
        loadSound(dnaSpawnBuffer, "assets/audio/sfx_dna_spawn.wav");
        loadSound(gameOverBuffer, "assets/audio/sfx_gameover.wav");
        loadSound(winBuffer,      "assets/audio/sfx_win.wav");
        bgmPath = resolvePath("assets/audio/bgm_cyber_lab.wav");

        return ok;
    }
};

} // namespace nv
