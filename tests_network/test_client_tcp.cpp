#include "../src/Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../src/Tools/Network/NetworkStruct.hpp"
#include <iostream>
#include <thread>

int main() {
  NetworkClient client;

  if (!client.connectTCP("127.0.0.1", 4242)) {
    std::cerr << "Impossible de se connecter au serveur TCP !" << std::endl;
    return 1;
  }

  std::cout << "Connecté au serveur TCP" << std::endl;

  // Envoyer un message test
  Message msg;
  msg.payload = {0xDE, 0xAD, 0xBE, 0xEF};
  client.sendTCP(msg);
  std::cout << "Message envoyé au serveur !" << std::endl;

  // Recevoir les messages du serveur pendant ~2s
  for (int i = 0; i < 40; ++i) {
    Message recvMsg;
    if (client.recvTCP(recvMsg)) {
      std::cout << "Message TCP reçu : ";
      for (auto b : recvMsg.payload)
        std::cout << std::hex << int(b) << " ";
      std::cout << std::endl;
      break; // stop after first reply
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  std::cout << "Fin du test client TCP." << std::endl;
  return 0;
}
