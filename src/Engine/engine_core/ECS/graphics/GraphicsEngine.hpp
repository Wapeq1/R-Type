#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "../Components/Camera.hpp"
#include "../Components/Transform.hpp"
#include "../Components/Renderable.hpp"
#include "../Components/Texture.hpp"
#include "../Components/Text.hpp"
#include <iostream>
#include <unordered_map>
#include <functional>
#include <cstdint>

namespace ecs {

class World;

template<typename Component>
class sparse_array;

struct RenderOverlayHook {
    std::function<void(World&, float)> draw;
};

class GraphicRegisterSystem {
public:
    void operator()(World &w, const float dt,
        sparse_array<Transform>& trans,
        sparse_array<Renderable>& trend,
        sparse_array<Texture>& ttxtu,
        sparse_array<Text>& texts) const;
};

class GraphicsEngine {
public:
    virtual ~GraphicsEngine() = default;

    virtual void loadTexture(const std::string& id, const std::string& file) = 0;
    virtual void clear(void) = 0;
    virtual void display(void) = 0;

    virtual void drawSprite(const std::string& texture_id, const std::string& file, float x, float y, float rotation, float scale) = 0;
    // virtual void drawText(const std::string& tex_id, float x, float y, float rotation) = 0; more data to add text specs

    virtual sf::RenderWindow &getWindow(void) = 0;
};

class SFMLGraphicsEngine {
public:

    SFMLGraphicsEngine(unsigned int w, unsigned int h)
        : _window(sf::VideoMode({w, h}), "ECS Renderer") {}

    sf::Texture* loadTexture(const uint16_t& id, const std::string& file) {
        if (_textures.find(id) == _textures.end()) {
            sf::Texture tex;
            if (!tex.loadFromFile(file)) {
                std::cerr << "Error loading " << file << std::endl;
                return nullptr;
            }
            _textures[id] = std::move(tex);
        }
        return &_textures[id];
    }

    sf::Font* loadFont(const uint16_t& id, const std::string& file) {
        if (_fonts.find(id) == _fonts.end()) {
            sf::Font font;
            if (!font.openFromFile(file)) {
                std::cerr << "Error loading " << file << std::endl;
                return nullptr;
            }
            _fonts[id] = std::move(font);
        }
        return &_fonts[id];
    }

    void clear(void) {
        _window.clear();
    }

    void display(void) {
        _window.display();
    }

    void drawText(const sf::Font* font, float x, float y, float rotation,
        std::string text, unsigned int characterSize, sf::Color fillColor) {
        if (!font) return;

        // Create a text
        sf::Text t(*font, text);
        t.setPosition({x, y});
        // t.setRotation(sf::degrees(rotation));
        t.setCharacterSize(characterSize);
        t.setFillColor(fillColor);

        sf::FloatRect bounds = t.getLocalBounds();

        // Set origin to the center
        t.setOrigin(
            {bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f}
        );
         
        // Draw it
        _window.draw(t);
    }

    void drawSprite(const sf::Texture* tex, float x, float y, float rotation, float scale, sf::Color spriteColor) {
        if (!tex) return;

        sf::Sprite s(*tex);
        s.setPosition({x, y});
        s.setScale({scale, scale});
        sf::FloatRect bounds = s.getLocalBounds();
        // Center origin
        s.setOrigin(
            {bounds.size.x / 2.f,
            bounds.size.y / 2.f}
        );
        s.setRotation(sf::degrees(rotation));
        s.setColor(spriteColor);
        _window.draw(s);
    }
    
    void drawSprite(const sf::Texture* tex, const sf::IntRect& rect, float x, float y, float rotation, float scale, sf::Color spriteColor) {
        if (!tex) return;

        sf::Sprite s(*tex);
        s.setTextureRect(rect);
        s.setPosition({x, y});
        s.setScale({scale, scale});
        sf::FloatRect bounds = s.getLocalBounds();
        // Center origin
        s.setOrigin(
            {bounds.size.x / 2.f,
            bounds.size.y / 2.f}
        );
        s.setRotation(sf::degrees(rotation));
        s.setColor(spriteColor);
        _window.draw(s);
    }

    void renderAllDrawables(World &w, const float dt);

    void updateWindowFromCamera(const Camera &cam) {
        sf::View view;
        
        view.setCenter(sf::Vector2f{cam.centerX, cam.centerY});
        view.setRotation(sf::degrees(cam.rotation));
        view.setSize(sf::Vector2f{cam.sizeX, cam.sizeY});
        view.zoom(cam.zoom);

        _window.setView(view);
    }

    sf::RenderWindow &window(void) {
        return _window;
    }

    // sf::Event &event(void) {
    //     return _event;
    // }

    // void eventCheck(void) {
    //     _event
    // }

private:
    sf::RenderWindow _window;

    GraphicRegisterSystem _renderSystem;

    // sf::Event _event;
    std::unordered_map<uint16_t, sf::Texture> _textures;

    std::unordered_map<uint16_t, sf::Font> _fonts;
};

} //namespace ecs
