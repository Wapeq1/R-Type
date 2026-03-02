// GameFactory.hpp
#pragma once
#include "GameInstance.hpp"
#include <memory>
#include <functional>
#include <unordered_map>

class GameFactory {
public:
    using GameCreator = std::function<std::unique_ptr<IGameInstance>()>;
    
    static GameFactory& instance() {
        static GameFactory factory;
        return factory;
    }
    
    void registerGame(int gameId, GameCreator creator) {
        _creators[gameId] = creator;
    }
    
    std::unique_ptr<IGameInstance> createGame(int gameId) {
        auto it = _creators.find(gameId);
        if (it == _creators.end()) {
            return nullptr;
        }
        return it->second();
    }
    
private:
    std::unordered_map<int, GameCreator> _creators;
};

// Helper macro for easy registration
#define REGISTER_GAME(gameId, GameClass) \
    static bool _registered_##GameClass = []() { \
        GameFactory::instance().registerGame(gameId, []() -> std::unique_ptr<IGameInstance> { \
            return std::make_unique<GameClass>(); \
        }); \
        return true; \
    }();
