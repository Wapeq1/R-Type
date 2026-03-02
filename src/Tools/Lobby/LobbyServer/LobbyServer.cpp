#include "LobbyServer.hpp"
#include "../../Log/Logger.hpp"
#include <sstream>
#include <cstdlib>

static std::string generateId() {
    static const char chars[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::string id;
    for (int i = 0; i < 8; ++i)
        id += chars[rand() % (sizeof(chars) - 1)];
    return id;
}

LobbyServer::LobbyServer(NetworkServer &server) : _server(server) {}

void LobbyServer::start() {
    System::Logger::instance().log(System::LogType::SERVER_STARTED,
                                    "LobbyServer started");

    createDefaultRoom();

    _server.setOnClientConnect(
        [this](auto s) { onClientConnect(s); });

    _server.setOnClientDisconnect(
        [this](auto s) { onClientDisconnect(s); });

    _server.startTCPReceive(
        [this](const Message &m, auto s) { onMessage(m, s); });
}

// ================= NETWORK =================

void LobbyServer::onClientConnect(std::shared_ptr<ClientSession> session) {
    std::cout << "[LobbyServer] New client connected" << std::endl;
    auto player = std::make_shared<Player>();
    player->session = session;
    _players[session] = player;
    handleRequestGamesList(session);
}

void LobbyServer::onClientDisconnect(std::shared_ptr<ClientSession> session) {
    std::cout << "[LobbyServer] Client disconnected" << std::endl;
    auto player = getPlayer(session);
    if (player && player->currentRoom) {
        player->currentRoom->removePlayer(session);
    }
    _players.erase(session);
}

void LobbyServer::onMessage(const Message &msg,
                            std::shared_ptr<ClientSession> session) {

    std::cout << "[LobbyServer] Message received from client id: " << msg.seq << std::endl; 
    if (msg.payload.empty())
        return;

    uint8_t id = msg.payload[0];
    json payload = json::object();

    if (msg.payload.size() > 1) {
        payload = json::parse(
            std::string(msg.payload.begin() + 1, msg.payload.end()));
    }

    auto player = getPlayer(session);

    // === ROOM ROUTING ===
    if (player && player->currentRoom) {
        switch (id) {
        case 0x01: player->currentRoom->handlePresence(payload, session); return;
        case 0x06: handleLeaveRoom(session); player->currentRoom->handleLeaveRoom(session); return;
        case 0x07: player->currentRoom->handleReadyStatus(payload, session); return;
        case 0x08: player->currentRoom->handleAssetsStatus(payload, session); return;
        case 0x09: player->currentRoom->handleGameStartOk(session); return;
        case 0x0A: player->currentRoom->handleChatMessage(payload, session); return;
        case 0x0B: player->currentRoom->handleLive(session); return;
        case 0x0C: handleKickPlayer(payload, session); return;
        default: break;
        }
    }

    // === LOBBY ROUTING ===
    switch (id) {
    case 0x01: handlePresence(payload, session); break;
    case 0x02: handleRequestGamesList(session); break;
    case 0x03: handleCreateRoom(payload, session); break;
    case 0x04: handleRequestRoomsList(session); break;
    case 0x05: handleJoinRoom(payload, session); break;return;
    case 0x0B: handleQuit(session); break;
    case 0x0C: handleKickPlayer(payload, session); return;
    default:
        sendError(session, 0xE0, "Unknown message");
    }
}

// ================= LOBBY =================

void LobbyServer::handlePresence(const json &p,
                                 std::shared_ptr<ClientSession> s) {

    std::cout << "[LobbyServer] Handling presence" << std::endl;
    if (!p.contains("pseudo"))
        return sendError(s, 0xE0, "Missing pseudo");

    getPlayer(s)->pseudo = p["pseudo"];
    sendJson(s, 0x20, {{"pseudo", p["pseudo"]}});
}

void LobbyServer::handleRequestGamesList(std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling request for games list" << std::endl;
    json games = json::array();
    for (auto &g : _games)
        games.push_back({{"id", g.id}, {"name", g.name}});
    sendJson(s, 0x21, {{"games", games}});
}

void LobbyServer::handleCreateRoom(const json &p,
                                   std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling create room" << std::endl;

    std::string id;
    bool unique = false;

    while (!unique) {
        id = generateId();
        unique = true;
        for (auto &r : _rooms) {
            if (r->getId() == id) {
                unique = false;
                break;
            }
        }
    }

    auto room = std::make_shared<Room>(
        _nextUdpPort++, generateId(), p["lobby_name"],
        p["game_id"], p["max_players"]);

    if (_onGameStart)
        room->setOnGameStart(_onGameStart);

    _rooms.push_back(room);
    sendJson(s, 0x23, {{"room_id", room->getId()},
                       {"name", room->getLobbyName()},
                       {"game_id", room->getGameId()}});
}

void LobbyServer::handleRequestRoomsList(std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling request for rooms list" << std::endl;
    json rooms = json::array();
    for (auto &r : _rooms) {
        rooms.push_back({
            {"room_id", r->getId()},
            {"name", r->getLobbyName()},
            {"game_id", r->getGameId()},
            {"players", r->getPlayerCount()},
            {"max", r->getMaxPlayers()}
        });
    }
    sendJson(s, 0x22, {{"rooms", rooms}});
}

void LobbyServer::handleJoinRoom(const json &p,
                                 std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling join room" << std::endl;

    if (!p.is_object() || !p.contains("room_id") || !p["room_id"].is_string())
        return sendError(s, 0xE0, "Invalid payload for join room");

    auto room = getRoom(p["room_id"]);
    if (!room || !room->addPlayer(s, getPlayer(s)->pseudo))
        return sendError(s, 0xE3, "Room unavailable");

    getPlayer(s)->currentRoom = room;
    sendJson(s, 0x25, {{"room_id", room->getId()}});
    room->sendRoomState();
}

void LobbyServer::handleLeaveRoom(std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling leaving" << std::endl;
    sendJson(s, 0x26, json::object());
}

void LobbyServer::handleKickPlayer(
    const json& payload,
    std::shared_ptr<ClientSession> session)
{
    if (!payload.contains("room_id") || !payload.contains("pseudo"))
        return sendError(session, 0xE0, "Invalid kick payload");

    auto player = getPlayer(session);
    if (!player || !player->currentRoom)
        return sendError(session, 0xE1, "Not in a room");

    auto room = player->currentRoom;

    if (!room->isOwner(session))
        return sendError(session, 0xE4, "Only the room owner can kick players");

    auto targetPlayer = room->getPlayerByPseudo(payload["pseudo"]);
    if (!targetPlayer)
        return sendError(session, 0xE2, "Player not found");

    if (targetPlayer->session == session)
        return sendError(session, 0xE3, "Cannot kick yourself");

    sendJson(
        targetPlayer->session,
        0x27,
        {
            {"room_id", room->getId()},
            {"reason", "kicked"}
        }
    );

    room->removePlayer(targetPlayer->session);

    auto kickedLobbyPlayer = getPlayer(targetPlayer->session);
    if (kickedLobbyPlayer)
        kickedLobbyPlayer->currentRoom = nullptr;
}


void LobbyServer::handleQuit(std::shared_ptr<ClientSession> s) {
    std::cout << "[LobbyServer] Handling quit" << std::endl;
    sendJson(s, 0x2B, json::object());
}

// ================= UTILS =================

std::shared_ptr<Player>
LobbyServer::getPlayer(std::shared_ptr<ClientSession> s) {

    std::cout << "[LobbyServer] Getting player" << std::endl;
    return _players.count(s) ? _players[s] : nullptr;
}

std::shared_ptr<Room>
LobbyServer::getRoom(const std::string &id) {
    std::cout << "[LobbyServer] Getting room" << std::endl;
    for (auto &r : _rooms)
        if (r->getId() == id)
        return r;
    return nullptr;
}

void LobbyServer::sendJson(std::shared_ptr<ClientSession> s,
                           int id,
                           const json &p) {

    std::cout << "[LobbyServer] Sending JSON" << std::endl;
    Message m;
    auto d = p.dump();
    m.payload.push_back(id);
    m.payload.insert(m.payload.end(), d.begin(), d.end());
    m.length = static_cast<uint128_t>(m.payload.size());
    s->send(m);
}

void LobbyServer::sendError(std::shared_ptr<ClientSession> s,
                            int code,
                            const std::string &msg) {
    std::cout << "[LobbyServer] Sending error" << std::endl;
    sendJson(s, 0x2D, {{"code", code}, {"msg", msg}});
}

void LobbyServer::createDefaultRoom() {

    std::cout << "[LobbyServer] Creating default room" << std::endl;
    auto room = std::make_shared<Room>(
        _nextUdpPort++, "DefaultRoom",
        "Default Lobby", _games[0].id, 4);

    if (_onGameStart)
        room->setOnGameStart(_onGameStart);

    _rooms.push_back(room);
}
