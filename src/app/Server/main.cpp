/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** main
*/

#include "Utils/Error/Error.hpp"
#include "Core/CoreManager.hpp"
#include "../../Tools/Lobby/GameInstances/GameFactory.hpp"
#include "../../Games/rtype/ServerInstance/RtypeServerGame.hpp"
#include "../../Games/flappy/ServerInstance/FlappyServerGame.hpp"

int main(int argc, char *argv[])
{
    GameFactory::instance().registerGame(1, []() {
        return std::make_unique<RTypeServerGame>();
    });
    GameFactory::instance().registerGame(2, []() {
        return std::make_unique<FlappyServerGame>();
    });
    GameFactory::instance().registerGame(3, []() {
        return std::make_unique<FlappyServerGame>();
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
