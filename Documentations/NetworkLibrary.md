# Documentation de la librairie Network (Tools/Network)

Cette documentation couvre les services Client et Server pour TCP (lobby) et UDP (gameplay), la structure de message et la sérialisation (CRC32 + compression RLE).

- Localisation: `src/Tools/Network/`
  - `ClientNetworkService/`: Client TCP/UDP
  - `ServerNetworkService/`: Serveur TCP/UDP + sessions
  - `Serializer/`: Sérialisation de `Message`
  - `NetworkStruct.hpp`: Structure du message

## Objectifs
- Échanges fiables en TCP pour les phases de lobby/configuration.
- Échanges rapides en UDP pour le gameplay temps réel.
- Format de paquet compact et vérifié par CRC32.

## Structure d’un Message
```cpp
struct Message {
  uint32_t length;        // Longueur utile du payload (MSB = flag compression)
  std::vector<uint8_t> payload; // Données (compressées ou brutes)
  uint32_t crc;           // CRC32 du paquet (Length + Payload)
};
```

- Le MSB de `length` indique si le payload est compressé (`1 = compressé`).
- Le `crc` est calculé sur `[Length + Payload]`.

## Serializer (MessageSerializer)
Fonctions principales:
- `serialize(const Message &msg) -> std::vector<uint8_t>`
  - Tente une compression RLE (type PackBits). Si le résultat est plus petit, active le flag compression.
  - Construit `[Length | flag] + [Payload] + [CRC32]`.
- `deserialize(const std::vector<uint8_t>& buffer, Message &msg) -> bool`
  - Valide la taille, extrait `length`, flag, `payload`, `crc`.
  - Vérifie le CRC32, décompresse si nécessaire, alimente `msg`.
- `calculateCrc32(const uint8_t *data, size_t len) -> uint32_t`

### Compression RLE (style PackBits)
- Run: séquence de bytes identiques → encodée `[257 - count][byte]`.
- Literal: séquence de bytes distincts → encodée `[count - 1][bytes...]`.

## Client TCP/UDP (NetworkClient)
Fonctionnalités:
- `connectTCP(host, port) -> bool`: connexion au serveur TCP.
- `sendTCP(msg) -> bool`: envoi d’un message (sérialisé).
- `recvTCP(msg) -> bool`: lecture bloquante d’un message complet.
- `setupUDP(localPort = 0, localIp = "0.0.0.0") -> bool`: ouverture du socket UDP.
- `startUDPReceive(onMessage)`: réception asynchrone (callback).
- `sendUDP(msg, target) -> bool`: envoi UDP.
- `run()`: lance le `io_context` si nécessaire.
- `getIOContext() -> asio::io_context&`: accès au contexte pour `poll/run`.

### Exemple d’utilisation Client
```cpp
NetworkClient client;

// UDP
client.setupUDP(0);
client.startUDPReceive([&](const Message &msg, const asio::ip::udp::endpoint &sender){
  // traiter msg.payload
});

// TCP
if (client.connectTCP("127.0.0.1", 4242)) {
  Message out; out.payload = {0xAA,0xBB,0xCC,0xDD};
  client.sendTCP(out);
  Message in;
  if (client.recvTCP(in)) {
    // traiter in.payload
  }
}

// Envoi UDP
asio::ip::udp::endpoint serverEP(asio::ip::make_address("127.0.0.1"), 4243);
Message udpMsg; udpMsg.payload = {0x11,0x22,0x33,0x44};
client.sendUDP(udpMsg, serverEP);

// Boucle pour callbacks
for (int i = 0; i < 200; ++i) {
  client.getIOContext().poll();
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
}
```

## Serveur TCP/UDP (NetworkServer)
Fonctionnalités:
- TCP
  - `setupTCP(port)` ou `setupTCP(ip, port)`
  - `startAccept()`: démarre l’acceptation
  - `setOnClientConnect(cb)`: callback nouvelle connexion
  - `setOnClientDisconnect(cb)`: callback déconnexion
  - `startTCPReceive(cb)`: callback réception message par client
  - `sendTCP(client, msg)`: envoi vers un client
  - `broadcastTCP(msg, exclude)`: diffusion
- UDP
  - `setupUDP(port)` ou `setupUDP(ip, port)`
  - `startUDPReceive(cb)`: callback réception
  - `sendUDP(msg, endpoint)`: envoi
- Contexte
  - `run()`: lance un thread interne pour `io_context`
  - `join()`: si besoin d’attendre le thread
  - `disconnect()`: arrêt propre

### Exemple d’utilisation Serveur
```cpp
NetworkServer server;

// TCP
server.setupTCP(4242);
server.setOnClientConnect([&](std::shared_ptr<ClientSession> client){
  Message welcome; welcome.payload = {0xDE,0xAD,0xBE,0xEF};
  server.sendTCP(client, welcome);
});
server.startTCPReceive([&](const Message &msg, std::shared_ptr<ClientSession> client){
  // echo
  server.sendTCP(client, msg);
});

// UDP
server.setupUDP(4243);
server.startUDPReceive([&](const Message &msg, const asio::ip::udp::endpoint &sender){
  // echo
  server.sendUDP(msg, sender);
});

server.run();
// garder le main vivant (boucle, sleep, etc.)
```

## Cycle de vie et threading
- Les opérations asynchrones (accept/read/write TCP, recv UDP) sont pilotées par `asio::io_context`.
- Serveur: `run()` démarre un thread interne (`_ioThread`). Le main doit rester vivant.
- Client: peut utiliser `run()` ou `poll()`/`run()` manuellement.

## Bonnes pratiques
- Toujours vérifier les retours (`bool`) des fonctions réseau.
- Ne pas bloquer dans les callbacks (utiliser des files/queues si traitement long).
- En TCP, sérialiser et envoyer des messages atomiques; côté serveur, utiliser une file d’attente par session.
- En UDP, anticiper pertes et ordre non garanti; ajouter séquences/acks au-dessus si nécessaire.
- Gérer la déconnexion propre via `disconnect()`.

## Dépannage
- Ports utilisés: TCP 4242, UDP 4243 (exemples). Vérifier firewall et permissions.
- En cas de CRC invalide, inspecter `serialize/deserialize` et l’intégrité des buffers.
- Si les callbacks ne déclenchent pas: s’assurer que `io_context` tourne (`run/poll`).

## Tests fournis
- `tests_network/test_client_tcp_udp.cpp`: client de démonstration.
- `tests_network/test_server_tcp_udp.cpp`: serveur de démonstration.

Ces deux programmes montrent la configuration, l’échange de messages en TCP (bienvenue + echo) et UDP (echo), et l’usage de `io_context`.
