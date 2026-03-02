#include "../src/Tools/Json/json.hpp"
#include "../src/Tools/Log/Logger.hpp"
#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

using json = nlohmann::json;

// ================= HELPERS =================

void send_msg(NetworkClient &client, uint8_t msgId,
              const json &payload = json::object()) {
    Message msg;
    std::string payloadStr = payload.dump();

    msg.payload.push_back(msgId);
    if (!payloadStr.empty()) {
        msg.payload.insert(msg.payload.end(),
                        payloadStr.begin(),
                        payloadStr.end());
    }
    msg.length = msg.payload.size();

    assert(client.sendTCP(msg));
}

std::pair<uint8_t, json> recv_msg(NetworkClient &client) {
    Message response;

    for (int i = 0; i < 50; ++i) {
        if (client.recvTCP(response))
        break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (response.payload.empty())
        throw std::runtime_error("No response from server");

    uint8_t msgId = response.payload[0];
    json payload = json::object();

    if (response.payload.size() > 1) {
        payload = json::parse(
            std::string(response.payload.begin() + 1,
                        response.payload.end()));
    }

    return {msgId, payload};
}

// ================= TESTS =================

void test_presence(NetworkClient &client) {
    std::cout << "[TEST] PRESENCE (Lobby)" << std::endl;

    send_msg(client, 0x01, {{"pseudo", "TestUser"}});

    auto [id, payload] = recv_msg(client);
    assert(id == 0x20);
    assert(payload["pseudo"] == "TestUser");

    std::cout << "  ✔ PRESENCE OK\n";
}

std::string test_create_room(NetworkClient &client) {
    std::cout << "[TEST] CREATE_ROOM" << std::endl;

    send_msg(client, 0x03,
            {{"lobby_name", "TestRoom"},
                {"game_id", 42},
                {"max_players", 2}});

    auto [id, payload] = recv_msg(client);
    assert(id == 0x23);
    assert(payload.contains("room_id"));

    std::string roomId = payload["room_id"];

    std::cout << "  ✔ Room created: " << roomId << "\n";
    return roomId;
}

void test_join_room(NetworkClient &client, const std::string &roomId) {
    std::cout << "[TEST] JOIN_ROOM" << std::endl;

    send_msg(client, 0x05, {{"room_id", roomId}});

    auto [id, payload] = recv_msg(client);
    assert(id == 0x25);
    assert(payload["room_id"] == roomId);

    std::cout << "  ✔ Joined room\n";
}

void test_room_presence(NetworkClient &client) {
    std::cout << "[TEST] PRESENCE (Room)" << std::endl;

    send_msg(client, 0x01, {{"pseudo", "TestUser"}});

    auto [id, payload] = recv_msg(client);
    assert(id == 0x24);
    assert(payload["event"] == "joined");

    std::cout << "  ✔ Room presence OK\n";
}

void test_ready_and_game_start(NetworkClient &client) {
    std::cout << "[TEST] READY → GAME_START" << std::endl;

    send_msg(client, 0x07, {{"ready", true}});

    // ROOM UPDATE
    auto [id1, payload1] = recv_msg(client);
    assert(id1 == 0x24);
    assert(payload1["event"] == "updated");

    // GAME START
    auto [id2, payload2] = recv_msg(client);
    assert(id2 == 0x29);
    assert(payload2.contains("port"));

    std::cout << "  ✔ Game started on UDP port "
                << payload2["port"] << "\n";
}

void test_quit(NetworkClient &client) {
    std::cout << "[TEST] QUIT" << std::endl;

    send_msg(client, 0x0B);

    auto [id, _] = recv_msg(client);
    assert(id == 0x0B);

    std::cout << "  ✔ Quit OK\n";
}

// ================= MAIN =================

int main(int argc, char **argv) {
    System::Logger::instance().initLogger(System::LogMode::TERMINAL);

    int port = 8080;
    if (argc > 1)
        port = std::atoi(argv[1]);

    NetworkClient client;

    std::cout << "Connecting to server on port " << port << "...\n";
    if (!client.connectTCP("127.0.0.1", port)) {
        std::cerr << "Failed to connect\n";
        return 1;
    }

    try {
        test_presence(client);
        std::string roomId = test_create_room(client);
        test_join_room(client, roomId);
        test_room_presence(client);
        test_ready_and_game_start(client);
        test_quit(client);
    } catch (const std::exception &e) {
        std::cerr << "❌ TEST FAILED: " << e.what() << "\n";
        client.disconnect();
        return 1;
    }

    client.disconnect();
    std::cout << "\n✅ ALL TESTS PASSED\n";
    return 0;
}
