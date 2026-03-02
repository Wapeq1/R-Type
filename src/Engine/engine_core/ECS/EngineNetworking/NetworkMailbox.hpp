#pragma once
#include "../../../../Tools/Lobby/GameInstances/GameInstance.hpp"
#include <iostream>
#include <limits>
#include <queue>

namespace ecs {

using PlayerID = uint32_t;

// player id will be set to uint32_t max value
struct NetworkMessage {
    uint8_t type;
    ecs::PlayerID playerId;
    std::vector<uint8_t> data;
    // Add whatever you need
};

template<typename T>
class LockedQueue {
public:
    void push(const T& var) {
        std::lock_guard<std::mutex> lock(_mx);

        _queue.push(std::move(var));
    }

    std::optional<T> pop() {
        std::lock_guard<std::mutex> lock(_mx);

        if (_queue.empty())
            return std::nullopt;

        T var = std::move(_queue.front());
        _queue.pop();
        return var;
    }
private:
    std::queue<T> _queue;
    std::mutex _mx;
};

class NetworkInbox {
public:

    std::unordered_map<uint8_t, LockedQueue<NetworkMessage>> queues;

    void setEndpointToPlayer(std::unordered_map<asio::ip::udp::endpoint, ecs::PlayerID> endpointToPlayer) {
        std::lock_guard<std::mutex> lock(_mx);

        endpointToPlayer = _endpointToPlayer;
    }

    void setEndpointToPlayerFromPlayerInfo(std::vector<PlayerPseudoAndEndpoint> players) {
        std::lock_guard<std::mutex> lock(_mx);

        for (ecs::PlayerID i = 0; i < players.size(); ++i) {
            _endpointToPlayer.emplace(
                players[i].udpEndpoint,
                _lastRegisteredID
            );
            ++_lastRegisteredID;
        }
    }

    void addPlayerIDFromEndpoint(asio::ip::udp::endpoint endpoint) {
        std::lock_guard<std::mutex> lock(_mx);

        _endpointToPlayer.emplace(endpoint, _lastRegisteredID);
        ++_lastRegisteredID;
    }

    std::optional<ecs::PlayerID> getPlayerIDFromEndpoint(const asio::ip::udp::endpoint& sender) {
        std::lock_guard<std::mutex> lock(_mx);

        auto it = _endpointToPlayer.find(sender);
        if (it == _endpointToPlayer.end()) {
            // Unknown sender, ignore or log
            return std::nullopt;
        }
        return it->second;
    }

private:
    ecs::PlayerID _lastRegisteredID = 0;
    std::unordered_map<asio::ip::udp::endpoint, ecs::PlayerID> _endpointToPlayer;
    std::mutex _mx;
};

} // namespace ecs
