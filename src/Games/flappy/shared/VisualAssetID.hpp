// Shared/VisualAssetID.hpp
#pragma once

#include <SFML/Graphics/Rect.hpp> // sf::IntRect (SFML 3)
#include <SFML/System/Vector2.hpp>
#include <string>
#include <unordered_map>
#include <cstdint>

namespace flappy {

enum FlappyMessageType : uint8_t {
    MSG_STARTED         =   0x50,
    MSG_STARTED_ACK     =   0x51,
};

enum class VisualAssetID : uint16_t {
    Player1 = 1,
    Player2 = 2,
    Player3 = 3,
    BackgroundDay = 4,
    BackgroundNight = 5,
    Ground = 6,
    PipeRed = 7,
    PipeGreen = 8,
};

struct SpriteInfo {
    std::string path;
    sf::IntRect rect;
};

inline const std::unordered_map<VisualAssetID, SpriteInfo> AssetIDtoPath = {
    { VisualAssetID::Player1, {"./src/Games/flappy/assets/sprites/yellowbird-midflap.png", sf::Rect<int>({0, 0}, {34, 24})} },
    { VisualAssetID::Player2, {"./src/Games/flappy/assets/sprites/bluebird-midflap.png", sf::Rect<int>({0, 0}, {34, 24})} },
    { VisualAssetID::Player3, {"./src/Games/flappy/assets/sprites/redbird-midflap.png", sf::Rect<int>({0, 0}, {34, 24})} },
    { VisualAssetID::BackgroundDay, {"./src/Games/flappy/assets/sprites/background-day.png", sf::Rect<int>({0, 0}, {288, 512})} },
    { VisualAssetID::BackgroundNight, {"./src/Games/flappy/assets/sprites/background-night.png", sf::Rect<int>({0, 0}, {288, 512})} },
    { VisualAssetID::Ground, {"./src/Games/flappy/assets/sprites/base.png", sf::Rect<int>({0, 0}, {336, 112})} },
    { VisualAssetID::PipeRed, {"./src/Games/flappy/assets/sprites/pipe-red.png", sf::Rect<int>({0, 0}, {52, 320})} },
    { VisualAssetID::PipeGreen, {"./src/Games/flappy/assets/sprites/pipe-green.png", sf::Rect<int>({0, 0}, {52, 320})} },
};

} // namespace ecs
