#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../src/Tools/Network/NetworkStruct.hpp"
#include <asio.hpp>
#include <iostream>
#include <thread>

int main() {
  NetworkClient client;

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
  client.run();

  // Endpoint du serveur
  asio::ip::udp::endpoint server_endpoint(asio::ip::make_address("127.0.0.1"),
                                          4243);

  Message msg;
  msg.payload = {0xde, 0xad, 0xbe, 0xef};

  if (client.sendUDP(msg, server_endpoint)) {
    std::cout << "Message UDP envoyé au serveur !" << std::endl;
  } else {
    std::cerr << "Erreur en envoyant le message UDP\n";
  }

  std::this_thread::sleep_for(std::chrono::seconds(2));
  return 0;
}
