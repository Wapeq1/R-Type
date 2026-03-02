# Documentation de la librairie Lobby (Tools/Lobby)

Cette documentation couvre la librairie Lobby située dans `src/Tools/Lobby/`. Elle est divisée en deux grandes parties:
- Partie Serveur: LobbyServer & Room
- Partie Client: LobbyClient & UI (LobbyGraphic)

Elle détaille les responsabilités, le protocole, les callbacks, et fournit des exemples d’utilisation.

---

## 1) Partie Serveur — LobbyServer & Room

### 1.1. Vue d’ensemble
- `LobbyServer`: gère les connexions TCP, l’authentification (presence), la liste des jeux, la création et la liste des rooms, l’entrée/sortie des rooms, le routage des messages vers la room courante du joueur.
- `Room`: représente une salle de jeu. Gère les joueurs (ajout/suppression), l’état ready, le chat, le démarrage du jeu (UDP), la diffusion de l’état de room.

Arborescence:
- `LobbyServer.hpp/.cpp`
- `Room.hpp/.cpp`

### 1.2. Protocole (extrait)
Le protocole est décrit en détail dans `Documentations/PROTOCOL.md`. Rappels côté serveur:
- Client → Serveur
  - `0x01` PRESENCE
  - `0x02` REQUEST_GAMES_LIST
  - `0x03` CREATE_ROOM
  - `0x04` REQUEST_ROOMS_LIST
  - `0x05` JOIN_ROOM
  - `0x06` LEAVE_ROOM
  - `0x07` READY_STATUS
  - `0x08` ASSETS_STATUS
  - `0x09` GAME_START_OK
  - `0x0A` CHAT_MESSAGE
  - `0x0B` QUIT
  - `0x0C` LIVE
- Serveur → Client
  - `0x20` PRESENCE_ACK
  - `0x21` GAMES_LIST
  - `0x22` ROOMS_LIST
  - `0x23` ROOM_CREATED
  - `0x24` ROOM_UPDATE
  - `0x25` JOIN_ROOM_ACK
  - `0x26` LEAVE_ROOM_ACK
  - `0x29` GAME_START
  - `0x2A` CHAT_MESSAGE
  - `0x2B` QUIT_ACK
  - `0x2C` LIVE_ACK
  - `0x2D` ERROR

### 1.3. LobbyServer — API et fonctionnement
Principaux membres et responsabilités:
- `_server`: instance `NetworkServer` pour callbacks TCP.
- `_players`: map session → Player (pseudo, room courante).
- `_rooms`: vector de rooms vivantes.
- `_games`: liste des jeux disponibles (id, nom, assets).
- `_onGameStart`: callback appelé par une room quand un jeu démarre.

Callbacks réseau:
- `onClientConnect(session)`: enregistre le joueur.
- `onClientDisconnect(session)`: enlève le joueur de sa room si besoin, nettoie.
- `onMessage(msg, session)`: parse `msg.payload[0]` (opcode), route vers Lobby ou Room selon si le joueur est dans une room.

Handlers Lobby (exemples):
- `handlePresence(json, session)`: enregistre le pseudo, répond `0x20`.
- `handleRequestGamesList(session)`: répond `0x21` avec `{ games: [...] }`.
- `handleCreateRoom(json, session)`: crée une room, répond `0x23 { room_id }`.
- `handleRequestRoomsList(session)`: répond `0x22 { rooms: [...] }`.
- `handleJoinRoom(json, session)`: ajoute le joueur à la room, répond `0x25` puis diffuse état via `room->sendRoomState()`.
- `handleLeaveRoom(session)`: répond `0x26`.
- `handleQuit(session)`: répond `0x2B`.

Utilitaires:
- `sendJson(session, id, json)`: envoi d’un message serveur→client.
- `sendError(session, code, msg)`: envoi `0x2D`.
- `createDefaultRoom()`: crée une room par défaut au démarrage.

### 1.4. Room — API et fonctionnement
Principaux membres et responsabilités:
- `Room(udpPort, roomId, lobbyName, gameId, maxPlayers)`.
- `addPlayer(session, pseudo)` / `removePlayer(session)`.
- `handlePresence`, `handleReadyStatus`, `handleChatMessage`, `handleAssetsStatus`, `handleLeaveRoom`, `handleGameStartOk`, `handleLive`.
- `sendRoomState()`: diffuse l’état complet aux joueurs via `0x24`.
- `startGame()`: configure UDP, lance le thread de game loop, diffuse `0x29 { port }`, appelle `_onGameStart(roomId, gameId)` si défini.

Diffusions:
- `broadcast(msgId, payload, exclude)`: envoie à tous les joueurs de la room.

Messages typiques:
- ROOM_UPDATE `0x24` — `{ room_id, lobby_name, game_id, max_players, event, players: [{ pseudo, ready }], started }`
- CHAT `0x2A` — `{ pseudo, msg }`
- LIVE_ACK `0x2B` sur `handleLive`

### 1.5. Exemple d’utilisation côté serveur
```cpp
NetworkServer tcpServer;
LobbyServer lobby(tcpServer);

// Optionnel: callback quand une room démarre un jeu
lobby.start();
```

Pour intégrer une logique de démarrage de jeu spécifique:
```cpp
std::function<void(std::string,int)> onGameStart = [](std::string roomId, int gameId){
    // Charger le jeu gameId pour la room roomId, préparer assets, etc.
};
// Passé aux rooms lors de leur création via LobbyServer si configuré
```

---

## 2) Partie Client — LobbyClient & UI

### 2.1. Vue d’ensemble
- `LobbyClient`: gère la connexion TCP, l’envoi des opcodes, la réception, les handlers côté client, et expose une API haut-niveau pour l’UI.
- `LobbyGraphic`: module UI (Qt) qui pousse des commandes vers le client et consomme des événements.

Arborescence:
- `LobbyClient.hpp/.cpp`
- `LobbyClient/LobbyGraphic/...`

### 2.2. API publique (haut-niveau)
- Démarrage:
  - `run()` — lance thread réseau + UI.
  - `runThread()` / `launchClient()` — uniquement réseau.
  - `runGraphical()` — uniquement UI.
- Configuration:
  - `setIP(std::string)`, `setPort(int)`, `onGameStart(GameStartCallback)`.
- Commandes réseau:
  - `shutdown()` → `0x0B`
  - `send_presence(username)` → `0x01 { pseudo }`
  - `send_games_list_request()` → `0x02`
  - `send_room_creation(max, name, gameId)` → `0x03`
  - `send_roomlist_request()` → `0x04`
  - `send_join_room_request(room_id)` → `0x05`
  - `send_leave_room_request()` → `0x06`
  - `send_ready_status(bool)` → `0x07`
  - `send_assets_status()` → `0x08`
  - `send_game_start_request()` → `0x09`
  - `send_chat_message(msg)` → `0x0A`
  - `send_liveness_ping()` → `0x0C` (selon protocole)
- Événements UI (thread-safe):
  - `popServerEvents()` retourne `std::vector<ServerEvent>` avec `type` (`ROOM_JOINED`, `ROOM_UPDATE`, `GAME_START`, `CHAT_MESSAGE`, `ERROR_MSG`, etc.) et `data` JSON.
  - Getters: `getRooms()`, `getCurrentRoom()`, `isInRoom()`, `getUdpPort()`.

### 2.3. Réception et handlers
- Boucle `receiveLoop()` parse le paquet, identifie l’opcode et invoque `_serverHandlers[id]`.
- Handlers principaux:
  - `handlePresenceAck(0x20)` — affiche pseudo.
  - `handleGamesList(0x21)` — met à jour `_availableGames`.
  - `handleRoomsList(0x22)` — met à jour `_availableRooms` (id, name, gameId, maxPlayers, currentPlayerCount).
  - `handleRoomUpdate(0x24)` — met à jour `_currentRoom`, pousse `ROOM_UPDATE`.
  - `handleJoinRoomAck(0x25)` — set `_inRoomStatus=true`, `ROOM_JOINED`.
  - `handleLeaveRoomAck(0x26)` — reset `_currentRoom`, `_inRoomStatus=false`.
  - `handleGameStart(0x29)` — set `_gameUdpPort`, pousse `GAME_START`, appelle `_onGameStart(port)` si défini.
  - `handleChatMessage(0x2A)` — pousse `CHAT_MESSAGE`.
  - `handleQuitAck(0x2B)` — arrête le thread.
  - `handleLiveAck(0x2C)` — heartbeat.
  - `handleError(0x2D)` — affiche erreur.

### 2.4. Intégration UI (schéma)
- Le thread UI produit des commandes haut-niveau (ex: `PRESENCE`, `ROOMS_LIST`, `JOIN_ROOM <id>`, `READY_STATUS true`, `CHAT_MESSAGE "..."`).
- `LobbyClient::treatInputs()` lit la commande, appelle `command_handler(cmd, args)` qui mappe vers les fonctions `send_*` correspondantes.
- Les événements réseau sont poussés via `pushEvent(type, data)` et consommés par l’UI pour rafraîchir l’affichage.

### 2.5. Exemples d’utilisation côté client
Initialisation simple sans UI:
```cpp
LobbyClient client(4242, "127.0.0.1");
client.runThread();

client.send_presence("Alice");
client.send_games_list_request();
client.send_room_creation(4, "Lobby de test", 42);
client.send_roomlist_request();
client.send_join_room_request("DefaultRoom");
client.send_ready_status(true);
client.send_chat_message("Hello world!");

client.onGameStart([](int udpPort){
    std::cout << "Start game on UDP port: " << udpPort << std::endl;
});

// Consommation des événements (exemple)
for (;;) {
    for (auto &ev : client.popServerEvents()) {
        // switch ev.type ...
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
}
```

Avec UI (`LobbyGraphic`):
```cpp
LobbyClient client(4242, "127.0.0.1");
client.run(); // lance réseau + graphique
```

### 2.6. Bonnes pratiques côté client
- Protéger l’accès aux données partagées via les mutex fournis (`_dataMutex`, `_eventMutex`).
- Toujours respecter les structures JSON attendues par le protocole.
- Utiliser `onGameStart` pour connecter le lobby à votre moteur de jeu.
- Gérer proprement la déconnexion (`shutdown()` ou `QUIT_ACK`).

---

## 3) Erreurs & Codes
Se référer à `Documentations/PROTOCOL.md` pour la liste complète (`0xE0` à `0xEA`).
- Le serveur envoie `0x2D { code, message }`.
- Le client logue et peut afficher une notification UI.

---

## 4) Logging
La librairie s’appuie sur `Tools/Log`.
- Exemple côté serveur: `System::Logger::instance().log(System::LogType::SERVER_STARTED);`
- Exemple côté room: `System::Logger::instance().log(System::LogType::GAME_STARTED, roomId);`
Voir `Documentations/LoggerLibrary.md` pour les détails (modes, niveaux, types, exemples).

---

## 5) Points d’extension
- Validation accrue des payloads JSON côté serveur (types, champs requis).
- Gestion d’assets (`0x27/0x28`) pour vérification et distribution.
- Authentification et gestion d’identifiants persistants.
- Ajout de rate limiting (`0xE9`).
- Persistance de rooms et reprise en cas de crash.