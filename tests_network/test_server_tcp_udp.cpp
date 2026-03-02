#include "../src/Tools/Log/Logger.hpp"
#include "../src/Tools/Network/NetworkStruct.hpp"
#include "../src/Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

int main() {
  System::Logger::instance().initLogger(System::LogMode::TERMINAL);
  System::Logger::instance().addAllLevelsToDisplay();

  NetworkServer server;

  // -----------------
  // TCP Setup (Lobby)
  // -----------------
  int tcpPort = 4242;
  server.setupTCP(tcpPort);
  std::cout << "TCP server lancé sur le port " << tcpPort << "..." << std::endl;

  // Définir le CALLBACK de connexion (ce qui remplace ta boucle d'acceptation)
  server.setOnClientConnect([&](std::shared_ptr<ClientSession> client) {
    std::cout << "Nouveau client TCP connecté (via callback) ! Envoi d'un "
                 "message de bienvenue..."
              << std::endl;
    // Message de bienvenue
    Message welcomeMsg;
    welcomeMsg.payload = {0xDE, 0xAD, 0xBE, 0xEF};
    server.sendTCP(client, welcomeMsg);
    // Pas besoin de thread client ici, la session gère l'async_read elle-même.
  });

  // Définir le CALLBACK de réception TCP
  server.startTCPReceive(
      [&](const Message &msg, std::shared_ptr<ClientSession> client) {
        std::cout << "[TCP Callback] Message reçu : ";
        for (auto b : msg.payload)
          std::cout << std::hex << int(b) << " ";
        std::cout << std::dec << "\n";
        // Echo back (tout se passe dans le thread ASIO)
        server.sendTCP(client, msg);
      });

  // -----------------
  // UDP Setup (Jeu)
  // -----------------
  int udpPort = 4243;
  server.setupUDP(udpPort);
  server.startUDPReceive(
      [&](const Message &msg, const asio::ip::udp::endpoint &sender) {
        std::cout << "[UDP Callback] Message reçu de " << sender << " : ";
        for (auto b : msg.payload)
          std::cout << std::hex << int(b) << " ";
        std::cout << std::dec << "\n";
        // Echo back
        server.sendUDP(msg, sender);
      });
  std::cout << "UDP server lancé sur le port " << udpPort << "..." << std::endl;

  // Lancer le contexte ASIO. Le thread _ioThread va gérer TOUTES les
  // opérations asynchrones (accept TCP, read TCP, read UDP, heartbeat)
  server.run();

  // Run for ~5 seconds to allow interactions, then shutdown
  for (int i = 0; i < 5; ++i) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  server.disconnect();
  std::cout << "Fin du test serveur TCP+UDP." << std::endl;
  return 0;
}