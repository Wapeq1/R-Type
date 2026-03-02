// GameInstance.hpp
#pragma once
#include "../../Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../../Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include <asio.hpp>
#include <memory>
#include <vector>

struct PlayerPseudoAndEndpoint {
    std::string pseudo;
    asio::ip::udp::endpoint udpEndpoint;
};

class IGameInstance {
public:
    virtual ~IGameInstance() = default;
    
    // Called by Room to start the game simulation
    // start method used by server side game
    virtual void start(
        NetworkServer* server,
        const std::vector<PlayerPseudoAndEndpoint>& players,
        bool isServer
    ) = 0;

    // Called by Room to start the game simulation
    // start method used by client side game
    virtual void start(
        NetworkClient* server,
        asio::ip::udp::endpoint clientEndpoint,
        bool isServer
    ) = 0;
    
    // Called by Room to stop the game
    virtual void stop() = 0;
    
    // Optional: handle incoming UDP messages from clients
    virtual void handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) = 0;
    
    // Check if game is still running
    virtual bool isRunning() const = 0;
};
