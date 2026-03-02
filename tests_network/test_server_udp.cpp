#include "../src/Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include <iostream>
#include <thread>

int main() {
  NetworkServer server;

  // Setup UDP
  server.setupUDP(4243);
  std::cout << "UDP server lancé sur le port 4243..." << std::endl;

  // Start async receive
  server.startUDPReceive(
      [&](const Message &msg, const asio::ip::udp::endpoint &sender) {
        std::cout << "[UDP Callback] Message reçu de " << sender << " : ";
        for (auto b : msg.payload)
          std::cout << std::hex << int(b) << " ";
        std::cout << std::dec << "\n";

        // Echo back
        server.sendUDP(msg, sender);
      });
  server.run();

  // Boucle simple pour envoyer un message à un client fictif (optionnel)
  while (true) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  std::cout << "Serveur UDP arrêté." << std::endl;

  return 0;
}
