#pragma once
#include <string>
#include <cstdint>
#include <SFML/Graphics/Text.hpp>

struct Text {
    float x;
    float y;
    uint16_t fontID;
    std::string fontPath;
    
    std::string text;
    
    unsigned int characterSize = 50;
    
    sf::Color fillColor = sf::Color::Black;
    int z_index = 0;

    sf::Font* fontPtr = nullptr; // Runtime cache
};
