#include "../src/Tools/Json/json.hpp"
#include "../src/Tools/Log/Logger.hpp"
#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

using json = nlohmann::json;

// Helper to send message
void send_msg(NetworkClient &client, uint8_t msgId,
              const json &payload = json::object()) {
  Message msg;
  std::string payloadStr;
  if (!payload.is_null()) {
    payloadStr = payload.dump();
  }
  msg.payload.push_back(msgId);
  if (!payloadStr.empty()) {
    msg.payload.insert(msg.payload.end(), payloadStr.begin(), payloadStr.end());
  }
  msg.length = msg.payload.size();
  assert(client.sendTCP(msg));
}

// Helper to receive message and return ID and Payload
std::pair<uint8_t, json> recv_msg(NetworkClient &client) {
  Message response;
  int retries = 50;
  while (retries-- > 0) {
    if (client.recvTCP(response)) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  if (response.payload.empty())
    throw std::runtime_error("Failed to receive message (empty)");

  uint8_t msgId = response.payload[0];
  json payload = json::object();
  if (response.payload.size() > 1) {
    std::string jsonStr(response.payload.begin() + 1, response.payload.end());
    try {
      if (!jsonStr.empty())
        payload = json::parse(jsonStr);
    } catch (...) {
    }
  }
  return {msgId, payload};
}

void test_redirection(int lobbyPort) {
  System::Logger::instance().initLogger(System::LogMode::TERMINAL);
  std::cout << "[TEST] Connecting to Lobby on port " << lobbyPort << "..."
            << std::endl;

  NetworkClient lobbyClient;
  if (!lobbyClient.connectTCP("127.0.0.1", lobbyPort)) {
    throw std::runtime_error("Failed to connect to Lobby");
  }

  // 1. Presence in Lobby
  std::cout << "[TEST] Sending PRESENCE to Lobby..." << std::endl;
  send_msg(lobbyClient, 0x01, {{"pseudo", "Tester"}});
  auto [msgId, payload] = recv_msg(lobbyClient);
  assert(msgId == 0x20); // PRESENCE_ACK

  // 2. Create Room
  std::cout << "[TEST] Sending CREATE_ROOM..." << std::endl;
  send_msg(lobbyClient, 0x03,
           {{"max_players", 1}, {"lobby_name", "TestRoom"}, {"game_id", 42}});

  auto [msgId2, payload2] = recv_msg(lobbyClient);
  std::cout << "[DEBUG] Received MsgID: " << std::hex << int(msgId2) << std::dec
            << std::endl;
  std::cout << "[DEBUG] Payload: " << payload2.dump() << std::endl;
  assert(msgId2 == 0x23); // ROOM_CREATED
  assert(payload2.contains("port"));
  int roomPort = payload2["port"];
  std::cout << "[TEST] Room created on port " << roomPort << std::endl;

  // 3. Disconnect from Lobby
  lobbyClient.disconnect();
  std::cout << "[TEST] Disconnected from Lobby." << std::endl;

  // 4. Connect to Room
  std::cout << "[TEST] Connecting to Room on port " << roomPort << "..."
            << std::endl;
  NetworkClient roomClient;
  // Give some time for the room server to start accepting
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  if (!roomClient.connectTCP("127.0.0.1", roomPort)) {
    throw std::runtime_error("Failed to connect to Room");
  }

  // 5. Presence in Room (Identify)
  std::cout << "[TEST] Sending PRESENCE to Room..." << std::endl;
  send_msg(roomClient, 0x01, {{"pseudo", "Tester"}});

  // Expect JOIN_ROOM broadcast (0x24)
  auto [msgId3, payload3] = recv_msg(roomClient);
  assert(msgId3 == 0x24);
  assert(payload3["event"] == "joined");
  std::cout << "[TEST] Joined Room successfully." << std::endl;

  // 6. Ready
  std::cout << "[TEST] Sending READY..." << std::endl;
  send_msg(roomClient, 0x07, {{"ready", true}});

  // Expect UPDATE broadcast (0x24)
  auto [msgId4, payload4] = recv_msg(roomClient);
  assert(msgId4 == 0x24);
  assert(payload4["event"] == "updated");

  // Expect GAME_START (0x29)
  auto [msgId5, payload5] = recv_msg(roomClient);
  assert(msgId5 == 0x29);
  assert(payload5.contains("port"));
  std::cout << "[TEST] Game Started on UDP port " << payload5["port"]
            << std::endl;

  roomClient.disconnect();
}

int main(int argc, char **argv) {
  int port = 8080;
  if (argc > 1) {
    port = std::atoi(argv[1]);
  }

  try {
    test_redirection(port);
    std::cout << "Redirection Test Passed!" << std::endl;
  } catch (const std::exception &e) {
    std::cerr << "Test failed: " << e.what() << std::endl;
    return 1;
  }
  return 0;
}
