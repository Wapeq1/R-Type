#include "../src/Tools/Network/NetworkStruct.hpp"
#include "../src/Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include <atomic>
#include <iostream>
#include <thread>

int main() {
  NetworkServer server;
  server.setupTCP(4242);
  std::cout << "TCP server lancé sur le port 4242..." << std::endl;

  server.setOnClientConnect([](std::shared_ptr<ClientSession> session) {
    std::cout << "Client connecté !" << std::endl;
  });

  server.setOnClientDisconnect([](std::shared_ptr<ClientSession> session) {
    std::cout << "Client déconnecté !" << std::endl;
  });

  server.startTCPReceive(
      [&server](const Message &msg, std::shared_ptr<ClientSession> session) {
        std::cout << "Message TCP reçu : ";
        for (auto b : msg.payload)
          std::cout << std::hex << int(b) << " ";
        std::cout << std::endl;

        Message reply;
        reply.payload = {0x01, 0x02, 0x03, 0x04};
        server.sendTCP(session, reply);
        std::cout << "Réponse envoyée au client !" << std::endl;
      });

  server.run(); // Starts the IO thread

  std::cout << "Serveur en attente (timeout court)..." << std::endl;

  // Wait for ~5 seconds then shutdown for CI determinism
  for (int i = 0; i < 5; ++i) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  server.disconnect();
  std::cout << "Fin du test serveur TCP." << std::endl;
  return 0;
}
