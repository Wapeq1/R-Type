// Shared/VisualAssetID.hpp
#pragma once

#include <SFML/Graphics/Rect.hpp> // sf::IntRect (SFML 3)
#include <SFML/System/Vector2.hpp>
#include <string>
#include <unordered_map>
#include <cstdint>

namespace rtype {

    struct GameState {
        bool inMenu = false;
        bool inMenutoGame = false;
        bool inGame = false;
        bool inLevelTransition = false;
        bool inEndTransition = false;
        bool inEnd = false;

        uint8_t playerCount = 0;
        uint8_t playersAlive = 0;
        uint8_t playersReady = 0;

        float changeSkinTimer = 0.f;
        float changeSkinDelay = 0.1f;

        float changeWeaponTimer = 0.f;
        float changeWeaponDelay = 0.1f;

        float menuToGameTimer = 0.f;
        float menuToGameDuration = 10.f;

        float sendStateTimer = 0.f;
        float sendStateDelay = 1.f;

        float timeBeforeDisconnect = 10.f;
    };

    enum RtypeMessageType : uint8_t {
        MSG_HEARTBEAT          =   0x42,
        MSG_GAME_STATE         =   0x50,
        MSG_GAME_STATE_ACK     =   0x51,
        MSG_PLAYER_WEAPON      =   0x60,
    };


}

struct ClientOwnInfo {
    std::string pseudo = "";
    uint32_t ID = 0;
};

namespace ecs {

enum class VisualAssetID : uint16_t {
    Player1 = 1,
    Player2 = 2,
    Player3 = 3,
    Player4 = 4,
    Player5 = 5,

    AllyBullet = 6,
    EnemyBullet = 7,
    EnemyBasic = 8,
    Tracker = 9,
    Castor = 10,
    Morgot = 11,

    ForceID =  12,
    Meteor1 =  13,
    Meteor2 =  14,

    BackgroundBlue = 15,
    Asteroid1 = 16,
    Asteroid2 = 17,
    PlanetBig = 18,
    PlanetSmall = 19,
    CastorPhase2 = 20,
    OldBackground = 21,
    OldStars = 22,
    OldFarPlanets = 23,
    OldRingPlanet = 24,
    OldBigPlanet = 25,

    BackgroundMenu = 26,
};

struct SpriteInfo {
    std::string path;
    sf::IntRect rect;
};

inline const std::unordered_map<uint16_t, sf::Color> ColorFromSkin = {
    {1, sf::Color::Cyan},
    {2, sf::Color::Magenta},
    {3, sf::Color::Green},
    {4, sf::Color::Red},
    {5, sf::Color::Blue}
};

inline const std::unordered_map<VisualAssetID, SpriteInfo> AssetIDtoPath = {
    { VisualAssetID::Player1, {"./src/Games/rtype/assets/player_sprite_sheet.png", sf::IntRect({33, 17 * 0}, {33, 17})} },
    { VisualAssetID::Player2, {"./src/Games/rtype/assets/player_sprite_sheet.png", sf::IntRect({33, 17 * 1}, {33, 17})} },
    { VisualAssetID::Player3, {"./src/Games/rtype/assets/player_sprite_sheet.png", sf::IntRect({33, 17 * 2}, {33, 17})} },
    { VisualAssetID::Player4, {"./src/Games/rtype/assets/player_sprite_sheet.png", sf::IntRect({33, 17 * 3}, {33, 17})} },
    { VisualAssetID::Player5, {"./src/Games/rtype/assets/player_sprite_sheet.png", sf::IntRect({33, 17 * 4}, {33, 17})} },

    { VisualAssetID::AllyBullet,  {"./src/Games/rtype/assets/ally_projectile.gif", sf::IntRect({0, 0}, {34, 34})} },
    { VisualAssetID::EnemyBullet, {"./src/Games/rtype/assets/enemy_projectile.gif", sf::IntRect({0, 0}, {34, 34})} },
    { VisualAssetID::EnemyBasic,  {"./src/Games/rtype/assets/base_enemy.gif", sf::IntRect({1, 3}, {32, 28})} },
    { VisualAssetID::Tracker, {"./src/Games/rtype/assets/tracker.gif", sf::IntRect({1, 1}, {32, 31})} },
    { VisualAssetID::Castor, {"./src/Games/rtype/assets/castor.gif", sf::IntRect({0, -220}, {141, 259})} },
    { VisualAssetID::Morgot, {"./src/Games/rtype/assets/morgot.gif", sf::IntRect({-350, -800}, {204, 155})} },

    { VisualAssetID::ForceID, {"./src/Games/rtype/assets/force.gif", sf::IntRect({33, 33}, {33, 33})} },
    { VisualAssetID::Meteor1, {"./src/Games/rtype/assets/asteroid1.png", sf::IntRect({0, 0}, {33, 39})} },
    { VisualAssetID::Meteor2, {"./src/Games/rtype/assets/asteroid2.png", sf::IntRect({0, 0}, {24, 24})} },

    { VisualAssetID::BackgroundBlue, {"./src/Games/rtype/assets/space_background_pack/Assets/Blue Version/layered/blue-with-stars.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::Asteroid1, {"./src/Games/rtype/assets/space_background_pack/Assets/Blue Version/layered/asteroid-1.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::Asteroid2, {"./src/Games/rtype/assets/space_background_pack/Assets/Blue Version/layered/asteroid-2.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::PlanetBig, {"./src/Games/rtype/assets/space_background_pack/Assets/Blue Version/layered/prop-planet-big.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::PlanetSmall, {"./src/Games/rtype/assets/space_background_pack/Assets/Blue Version/layered/prop-planet-small.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::CastorPhase2, {"./src/Games/rtype/assets/castor.gif", sf::IntRect({0, -220}, {141, 259})} },
    { VisualAssetID::OldBackground, {"./src/Games/rtype/assets/space_background_pack/Assets/Old Version/layers/parallax-space-backgound.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::OldStars, {"./src/Games/rtype/assets/space_background_pack/Assets/Old Version/layers/parallax-space-stars.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::OldFarPlanets, {"./src/Games/rtype/assets/space_background_pack/Assets/Old Version/layers/parallax-space-far-planets.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::OldRingPlanet, {"./src/Games/rtype/assets/space_background_pack/Assets/Old Version/layers/parallax-space-ring-planet.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::OldBigPlanet, {"./src/Games/rtype/assets/space_background_pack/Assets/Old Version/layers/parallax-space-big-planet.png", sf::IntRect({0, 0}, {0, 0})} },
    { VisualAssetID::BackgroundMenu, {"./src/Games/rtype/assets/menu_bg_2.png", sf::IntRect({0, 0}, {0, 0})} }
};
} // namespace ecs
