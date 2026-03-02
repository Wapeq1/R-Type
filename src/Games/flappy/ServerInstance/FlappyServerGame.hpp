#pragma once
#include "../../../Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../../../Tools/Network/NetworkStruct.hpp"
#include "../../../Tools/Lobby/GameInstances/GameInstance.hpp"
#include "../../../Engine/engine_core/ECS/Ecs.hpp"

#include "../shared/VisualAssetID.hpp"

#include <asio.hpp>
#include <thread>
#include <atomic>
#include <memory>
#include <queue>
#include <mutex>

class FlappyServerGame : public IGameInstance {
public:
    FlappyServerGame() = default;
    ~FlappyServerGame() override;
    
    void start(
        NetworkServer* server,
        const std::vector<PlayerPseudoAndEndpoint>& players,
        bool isServer
    ) override;

    void start(
        NetworkClient* server,
        asio::ip::udp::endpoint serverEndpoint,
        bool isServer
    ) override {return;}

    void stop() override;

    void handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) override;

    bool isRunning() const override;

private:
    void runGameLoop(NetworkServer* server, std::vector<PlayerPseudoAndEndpoint> players, bool isServer);
    void initializeGame(ecs::World& world, bool isServer);
    void registerComponents(ecs::World& world);
    void generatePlayers(ecs::World& world);
    void addSystems(ecs::World& world);
    void setupBasics(ecs::World& world);

    std::atomic<bool> _running{false};

    // Queue for incoming UDP messages
    ecs::NetworkInbox* _inbox = nullptr;
};