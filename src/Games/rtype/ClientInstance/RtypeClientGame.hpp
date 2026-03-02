// #pragma once

// #include "../../../Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
// #include <asio.hpp>

// void start_game(NetworkClient* server, asio::ip::udp::endpoint serverEndpoint, bool isServer);

#pragma once
#include "../../../Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../../../Tools/Network/NetworkStruct.hpp"
#include "../../../Tools/Lobby/GameInstances/GameInstance.hpp"
#include "../../../Engine/engine_core/ECS/Ecs.hpp"

#include "../shared/VisualAssetID.hpp"
#include "../shared/Components.hpp"

#include <asio.hpp>
#include <thread>
#include <atomic>
#include <memory>
#include <queue>
#include <mutex>
#include <SFML/Audio.hpp>

class RTypeClientGame : public IGameInstance {
public:
    RTypeClientGame() = default;
    ~RTypeClientGame() override;
    
    void start(
        NetworkServer* server,
        const std::vector<PlayerPseudoAndEndpoint>& players,
        bool isServer
    ) override {return;}

    void start(
        NetworkClient* server,
        asio::ip::udp::endpoint serverEndpoint,
        bool isServer
    ) override;
    
    void stop() override;
    
    void handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) override;
    
    bool isRunning() const override;
    
private:
    void runGameLoop(NetworkClient* server, asio::ip::udp::endpoint serverEndpoint, bool isServer);
    void initializeGame(ecs::World& world, bool isServer);

    std::thread _gameThread;
    std::atomic<bool> _running{false};

    // Queue for incoming UDP messages
    ecs::NetworkInbox* _inbox = nullptr;
    std::unique_ptr<sf::Music> _music;
};