/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** main
*/

#include "Utils/Error/Error.hpp"
#include "Core/CoreManager.hpp"
#include <SFML/Graphics.hpp>
#include "../../Tools/Lobby/GameInstances/GameFactory.hpp"
#include "../../Games/rtype/ClientInstance/RtypeClientGame.hpp"
#include "../../Games/flappy/ClientInstance/FlappyClientGame.hpp"

void helper() {
    Utils::Writer::writeHelp();    
}

int main(int argc, char *argv[])
{
    // needed for mac for some reason or else inputs dont register when released :/
#if defined(__APPLE__)
    sf::Window dummy(sf::VideoMode({1, 1}), "");
    dummy.close();
#endif

    if (argc == 2 && std::string(argv[1]) == "-h") {
        helper();
        return 0;
    }

    // maybe later avoid registering game manually have it done in the lobby or
    // somewhere else depending on how local is the game (maybe have to keep hard coding for
    // multiplayer games)
    GameFactory::instance().registerGame(1, []() {
        return std::make_unique<RTypeClientGame>();
    });
    GameFactory::instance().registerGame(2, []() {
        return std::make_unique<FlappyClientGame>();
    });
    GameFactory::instance().registerGame(3, []() {
        return std::make_unique<FlappyClientGame>();
    });
    try {
        std::vector<std::string> av;
        for (int i = 0; i < argc; i++) {
            std::string flag(argv[i]);
            av.emplace_back(argv[i]);
        }
        Core core(argc, av);
        core.run();
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 84;
    }
}
