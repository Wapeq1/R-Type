#include "Room.hpp"
#include "../../Log/Logger.hpp"
#include "../GameInstances/GameFactory.hpp"
#include <algorithm>
#include <chrono>
#include <sstream>

Room::Room(int udpPort,
           const std::string &roomId,
           const std::string &lobbyName,
           int gameId,
           int maxPlayers)
    : _udpPort(udpPort),
      _roomId(roomId),
      _lobbyName(lobbyName),
      _gameId(gameId),
      _maxPlayers(maxPlayers) {_playerConnectedToUdp = 0;}

Room::~Room() {
    _gameRunning = false;
    if (_gameThread.joinable())
        _gameThread.join();
}

// === Getters ===

int Room::getUdpPort() const { return _udpPort; }
std::string Room::getId() const { return _roomId; }
std::string Room::getLobbyName() const { return _lobbyName; }
int Room::getGameId() const { return _gameId; }
int Room::getMaxPlayers() const { return _maxPlayers; }
int Room::getPlayerCount() const { return static_cast<int>(_players.size()); }
bool Room::isGameStarted() const { return _gameStarted; }

std::shared_ptr<RoomPlayer>
Room::getPlayerByPseudo(const std::string& pseudo)
{
    auto it = std::find_if(_players.begin(), _players.end(),
        [&](const auto& p) {
            return p->pseudo == pseudo;
        });

    return (it != _players.end()) ? *it : nullptr;
}


void Room::setOnGameStart(std::function<void(std::string, int)> onGameStart) {
    // _onGameStart = onGameStart;
}

// === Player lifecycle ===

bool Room::addPlayer(std::shared_ptr<ClientSession> session, const std::string &pseudo) {
    if (_players.size() >= static_cast<size_t>(_maxPlayers))
        return false;

    auto player = std::make_shared<RoomPlayer>();
    player->session = session;
    player->pseudo = pseudo;
    player->ready = false;
    _players.push_back(player);

    if (_players.size() == 1) {
        _owner = player;
        std::cout << "[Room] " << pseudo << " is now the room owner" << std::endl;
    }

    return true;
}

void Room::removePlayer(std::shared_ptr<ClientSession> session) {
    auto it = std::find_if(_players.begin(), _players.end(),
                            [&session](const auto &p) {
                            return p->session == session;
                            });

    if (it == _players.end())
        return;

    bool wasOwner = (*it == _owner);
    _players.erase(it);

    if (wasOwner && !_players.empty()) {
        _owner = _players.front();
        std::cout << "[Room] Ownership transferred to " << _owner->pseudo << std::endl;

        // Maybe add a notification of ownership change ?

        // json ownerUpdate = {
        //     {"room_id", _roomId},
        //     {"event", "owner_changed"},
        //     {"new_owner", _owner->pseudo}
        // };
        // broadcast(0x24, ownerUpdate);
    }


    json update = {
        {"room_id", _roomId},
        {"event", "left"},
        {"players", json::array()}
    };

    for (const auto &p : _players) {
        update["players"].push_back({
            {"pseudo", p->pseudo},
            {"ready", p->ready}
        });
    }

    broadcast(0x24, update);
}

bool Room::isOwner(std::shared_ptr<ClientSession> session) const {
    if (!_owner || !session)
        return false;

    return _owner->session == session;
}

// === Handlers ===

void Room::handlePresence(const json &payload,
                          std::shared_ptr<ClientSession> session) {
    if (!payload.contains("pseudo")) {
        sendError(session, 0xE0, "Missing pseudo");
        return;
    }

    auto player = getPlayer(session);
    if (!player)
        return;

    player->pseudo = payload["pseudo"];

    json update = {
        {"room_id", _roomId},
        {"event", "joined"},
        {"players", json::array()}
    };

    for (const auto &p : _players) {
        update["players"].push_back({
            {"pseudo", p->pseudo},
            {"ready", p->ready}
        });
    }

    broadcast(0x24, update);
}

void Room::handleReadyStatus(const json &payload,
                             std::shared_ptr<ClientSession> session) {
    if (!payload.contains("ready"))
        return;

    auto player = getPlayer(session);
    if (!player)
        return;

    player->ready = payload["ready"];

    bool allReady = !_players.empty();

    json update = {
        {"room_id", _roomId},
        {"event", "updated"},
        {"players", json::array()}
    };

    for (const auto &p : _players) {
        update["players"].push_back({
            {"pseudo", p->pseudo},
            {"ready", p->ready}
        });
        if (!p->ready)
        allReady = false;
    }

    broadcast(0x24, update);

    if (allReady)
        startGame();
}

void Room::handleChatMessage(const json &payload,
                             std::shared_ptr<ClientSession> session) {

    std::cout << "[Room] Handling chat message:\n" << payload.dump() << std::endl;
    if (!payload.contains("msg"))
        return;

    auto player = getPlayer(session);
    if (!player)
        return;

    json msg = {
        {"pseudo", player->pseudo},
        {"msg", payload["msg"]}
    };

    broadcast(0x2A, msg);
}

void Room::handleAssetsStatus(const json &,
                              std::shared_ptr<ClientSession>) {
    // TODO: Implement asset status handling if needed
}

void Room::handleLeaveRoom(std::shared_ptr<ClientSession> session) {
    removePlayer(session);
}

void Room::handleGameStartOk(std::shared_ptr<ClientSession>) {
    // TODO: Implement if any acknowledgment is needed
}

void Room::handleLive(std::shared_ptr<ClientSession> session) {
    sendJson(session, 0x2B, json::object());
}

void Room::sendRoomState() {
    json state = {
        {"room_id", _roomId},
        {"lobby_name", _lobbyName},
        {"game_id", _gameId},
        {"max_players", _maxPlayers},
        {"event", "joined"},
        {"players", json::array()},
        {"started", _gameStarted}
    };

    for (const auto &p : _players) {
        state["players"].push_back({
            {"pseudo", p->pseudo},
            {"ready", p->ready},
            {"is_owner", p == _owner}
        });
    }

    broadcast(0x24, state);
}


// === Game ===

void Room::startGame() {
    if (_gameStarted)
        return;

    _gameStarted = true;

    _gameServer.setupUDP(_udpPort);

    // create game instance but dont start until all client conencted
    _gameInstance = GameFactory::instance().createGame(_gameId);
    if (!_gameInstance) {
        std::cerr << "Failed to create game with ID: " << 1 << std::endl;
        return;
    }

    _gameServer.startUDPReceive(
        [this](const Message &msg, const asio::ip::udp::endpoint &endpoint) {
            handleUDPMessage(msg, endpoint);
        }
    );

    _gameServer.run();  // <--- ADD THIS LINE

    json payload = {{"port", _udpPort}};
    broadcast(0x29, payload);

    _gameRunning = true;

    _gameThread = std::thread(&Room::runGameLoop, this);
}

void Room::handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& endpoint) {
    if (msg.payload.empty()) {
        return;
    }
    
    uint8_t msgType = msg.payload[0];
    
    if (msgType == 0x11) {
        // UDP Handshake message
        handleUDPHandshake(msg, endpoint);
    } else {
        // Other game messages - forward to game instance
        if (_gameInstance) {
            _gameInstance->handleUDPMessage(msg, endpoint);
        }
    }
}

void Room::handleUDPHandshake(const Message& msg, const asio::ip::udp::endpoint& endpoint) {
    // safety purpuses
    std::lock_guard<std::mutex> lock(_udpHandshakeMutex);
    // Extract pseudo from handshake message
    if (msg.payload.size() < 2) {
        std::cerr << "[Room] Invalid handshake message" << std::endl;
        return;
    }
    
    std::string pseudo(msg.payload.begin() + 1, msg.payload.end());
    
    std::cout << "[Room] UDP handshake from " << pseudo 
              << " at " << endpoint.address().to_string() 
              << ":" << endpoint.port() << std::endl;
    
    // Find the player and update their UDP endpoint
    for (auto& player : _players) {
        if (player->pseudo == pseudo) {
            player->udpEndpoint = endpoint;

            // if player wasnt connected before then up count to player connected
            if (!player->udpConnected) {
                ++_playerConnectedToUdp;
            }
            player->udpConnected = true;
            
            std::cout << "[Room] Player " << pseudo << " UDP connected!" << std::endl;
            
            // Send acknowledgment back to client
            Message ack;
            ack.payload.push_back(0x12); // UDP_HANDSHAKE_ACK
            ack.length = static_cast<uint128_t>(ack.payload.size());
            ack.crc = 0;
            _gameServer.sendUDP(ack, endpoint);
            return;
        }
    }
    
    std::cerr << "[Room] Unknown player in handshake: " << pseudo << std::endl;
}

void Room::runGameLoop() {
    // start_game();
    bool _playerMissing = true;
    while(_playerMissing) {
        {
            std::lock_guard<std::mutex> lock(_udpHandshakeMutex);
            if (_playerConnectedToUdp == _players.size()) {
                _playerMissing = false;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "[SERVER] ALL PLAYER CONNECTED CAN NOW START THE GAME\n";

    // Prepare player info
    std::vector<PlayerPseudoAndEndpoint> players;
    for (const auto& player : _players) {
        players.push_back({
            player->pseudo,
            player->udpEndpoint
        });
    }
    
    // Start the game
    _gameInstance->start(&_gameServer, players, true); // true = isServer
}

// === Utils ===

std::shared_ptr<RoomPlayer>
Room::getPlayer(std::shared_ptr<ClientSession> session) {
    auto it = std::find_if(_players.begin(), _players.end(),
                            [&session](const auto &p) {
                            return p->session == session;
                            });
    return (it != _players.end()) ? *it : nullptr;
}

void Room::sendJson(std::shared_ptr<ClientSession> session,
                    int msgId,
                    const json &payload) {
    Message msg;
    std::string data = payload.dump();

    msg.payload.push_back(static_cast<uint8_t>(msgId));
    msg.payload.insert(msg.payload.end(), data.begin(), data.end());
    msg.length = static_cast<uint128_t>(msg.payload.size());
    msg.crc = 0;

    session->send(msg);
}

void Room::broadcast(int msgId,
                     const json &payload,
                     std::shared_ptr<ClientSession> exclude) {
    for (const auto &p : _players) {
        if (p->session == exclude)
        continue;
        sendJson(p->session, msgId, payload);
    }
}

void Room::sendError(std::shared_ptr<ClientSession> session,
                     int code,
                     const std::string &message) {
    std::stringstream ss;
    ss << "0x" << std::hex << code;
    json payload = {{"code", ss.str()}, {"message", message}};
    sendJson(session, 0x2C, payload);
}
