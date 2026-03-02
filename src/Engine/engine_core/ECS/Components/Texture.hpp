#pragma once
#include <string>
#include <cstdint>
#include <SFML/Graphics/Sprite.hpp>

struct Texture {
    uint16_t texture_id;
    std::string texture_path;
    sf::Texture* texture_ptr = nullptr; // Runtime cache
    int z_index = 0;
    sf::IntRect rect = {{0, 0}, {0, 0}}; // SFML 3.0: {{x, y}, {w, h}}
    bool loaded = false;

    sf::Color spriteColor = sf::Color::White;
};
