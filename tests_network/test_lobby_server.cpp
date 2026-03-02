#include "../src/Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../src/Tools/Log/Logger.hpp"
#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../src/Tools/Json/json.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

using json = nlohmann::json;

// === Helpers TCP ===
void send_msg(NetworkClient &client, uint8_t msgId, const json &payload = json::object()) {
    Message msg;
    msg.payload.push_back(msgId);
    if (!payload.empty()) {
        std::string data = payload.dump();
        msg.payload.insert(msg.payload.end(), data.begin(), data.end());
    }
    msg.length = msg.payload.size();
    assert(client.sendTCP(msg));
}

std::pair<uint8_t, json> recv_msg(NetworkClient &client) {
    Message response;
    int retries = 50;
    while (retries-- > 0) {
        if (client.recvTCP(response)) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    if (response.payload.empty())
        throw std::runtime_error("Failed to receive message (empty)");

    uint8_t msgId = response.payload[0];
    json payload = json::object();
    if (response.payload.size() > 1) {
        std::string jsonStr(response.payload.begin() + 1, response.payload.end());
        if (!jsonStr.empty())
            payload = json::parse(jsonStr);
    }
    return {msgId, payload};
}

// === Tests ===
void test_presence(NetworkClient &client) {
    std::cout << "[TEST] PRESENCE..." << std::endl;
    send_msg(client, 0x01, {{"pseudo", "TestUser"}});

    auto [msgId, payload] = recv_msg(client);
    assert(msgId == 0x20); // PRESENCE_ACK
    assert(payload["pseudo"] == "TestUser");
    std::cout << "[TEST] PRESENCE OK." << std::endl;
}

std::string test_join_default_room(NetworkClient &client) {
    std::cout << "[TEST] JOIN DEFAULT ROOM..." << std::endl;

    send_msg(client, 0x04); // REQUEST_ROOMS_LIST
    auto [msgId, payload] = recv_msg(client);
    assert(msgId == 0x22);
    assert(!payload["rooms"].empty());

    std::string roomId = "DefaultRoom";
    send_msg(client, 0x05, {{"room_id", roomId}});

    auto [ackId, ackPayload] = recv_msg(client);
    assert(ackId == 0x25); // JOIN_ROOM_ACK
    std::cout << "[TEST] JOIN DEFAULT ROOM ACK: " << ackPayload.dump() << std::endl;
    auto [roomUpdateId, roomUpdatePayload] = recv_msg(client);
    std::cout << "[TEST] ROOM UPDATE: " << roomUpdatePayload.dump() << std::endl;

    // ASSETS_REQ si la room l'envoie
    // auto [assetId, assetPayload] = recv_msg(client);
    // assert(assetId == 0x27);

    std::cout << "[TEST] JOIN DEFAULT ROOM OK." << std::endl;
    return roomId;
}

void test_leave_room(NetworkClient &client) {
    std::cout << "[TEST] LEAVE ROOM..." << std::endl;
    send_msg(client, 0x06); // LEAVE_ROOM
    auto [leaveId, leavePayload] = recv_msg(client);
    assert(leaveId == 0x26); // LEAVE_ROOM_ACK
    std::cout << "[TEST] LEAVE ROOM OK." << std::endl;
}

void test_quit(NetworkClient &client) {
    std::cout << "[TEST] QUIT..." << std::endl;
    send_msg(client, 0x0B); // QUIT
    auto [quitId, quitPayload] = recv_msg(client);
    assert(quitId == 0x2B); // QUIT_ACK
    std::cout << "[TEST] QUIT OK." << std::endl;
}

int main() {
    System::Logger::instance().initLogger(System::LogMode::TERMINAL);

    NetworkClient client;
    int port = 8080;

    if (!client.connectTCP("127.0.0.1", port)) {
        std::cerr << "Failed to connect to server at localhost:" << port << std::endl;
        return 1;
    }

    try {
        test_presence(client);
        std::string roomId = test_join_default_room(client);
        test_leave_room(client);
        test_quit(client);

    } catch (const std::exception &e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        client.disconnect();
        return 1;
    }

    client.disconnect();
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
