#include "../src/Tools/Log/Logger.hpp"
#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../src/Tools/Network/NetworkStruct.hpp"
#include <asio.hpp>
#include <iostream>
#include <thread>

int main() {
  System::Logger::instance().initLogger(System::LogMode::TERMINAL);
  System::Logger::instance().addAllLevelsToDisplay();

  NetworkClient client;

  // =========================
  // Setup UDP
  // =========================
  if (!client.setupUDP(0)) {
    std::cerr << "Impossible de configurer le socket UDP\n";
    return 1;
  }
  client.startUDPReceive(
      [&](const Message &msg, const asio::ip::udp::endpoint &sender) {
        std::cout << "[UDP Callback] Message reçu de " << sender << " : ";
        for (auto b : msg.payload)
          std::cout << std::hex << int(b) << " ";
        std::cout << std::dec << "\n";
      }); // lance async_receive

  // =========================
  // Setup TCP
  // =========================
  if (!client.connectTCP("127.0.0.1", 4242)) {
    std::cerr << "Impossible de se connecter au serveur TCP\n";
    return 1;
  }
  std::cout << "Connecté au serveur TCP !\n";

  // =========================
  // Envoie un message TCP de test
  // =========================
  Message msg;
  msg.payload = {0xAA, 0xBB, 0xCC, 0xDD};

  if (client.sendTCP(msg)) {
    std::cout << "[TCP] Message envoyé : AA BB CC DD\n";
  }

  // =========================
  // Lecture TCP
  // =========================
  Message recvMsg;
  if (client.recvTCP(recvMsg)) {
    std::cout << "[TCP] Message reçu : ";
    for (auto b : recvMsg.payload)
      std::cout << std::hex << int(b) << " ";
    std::cout << std::dec << "\n";
  }

  // =========================
  // Envoie un message UDP
  // =========================
  asio::ip::udp::endpoint serverEP(asio::ip::make_address("127.0.0.1"), 4243);
  Message udpMsg;
  udpMsg.payload = {0x11, 0x22, 0x33, 0x44};

  if (client.sendUDP(udpMsg, serverEP)) {
    std::cout << "[UDP] Message envoyé au serveur !\n";
  }

  // =========================
  // Boucle pour traiter les callbacks UDP
  // =========================
  asio::io_context &ctx =
      client.getIOContext();      // nécessite d'ajouter getIOContext() dans
                                  // NetworkClient
  for (int i = 0; i < 200; ++i) { // ~2 secondes
    ctx.poll();
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  std::cout << "Fin du test client.\n";
  return 0;
}
