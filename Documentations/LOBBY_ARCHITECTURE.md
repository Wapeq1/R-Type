# Documentation Technique - Lobby

Ce document détaille l'architecture du Lobby du projet R-Type, divisé en deux couches distinctes : la couche Graphique (Qt) et la couche Réseau (Logique Client).

Pour les détails spécifiques sur les paquets et les Opcodes, veuillez vous référer à la documentation du protocole :
> 🔗 **[Voir la spécification du Protocole Réseau](./PROTOCOL.md)**

---

## 1. Lobby - Côté Graphique (GUI / Qt)

La partie graphique est gérée par **Qt 6**. Elle suit le pattern **Server Authoritative** : l'interface ne décide jamais de l'état final, elle reflète l'état du serveur.

### Architecture des Classes
* **`MainWindow`** : Fenêtre principale. Elle gère la navigation de haut niveau (Login -> Menu -> Game). Elle écoute les signaux globaux (`roomJoined`, `gameStarted`).
* **`MenuWidget`** : Conteneur principal du Lobby. Il gère la `QStackedLayout` pour basculer entre la liste des rooms et les détails d'une room.
* **`RoomDetailsWidget`** : Affiche les joueurs et le bouton "READY".
    * *Mécanisme Anti-Spam* : Le bouton "READY" se désactive (`setEnabled(false)`) immédiatement au clic pour éviter le flood réseau. Il ne se réactive que lors de la réception d'un `ROOM_UPDATE` venant du serveur.
* **`LobbyController`** : Le chef d'orchestre (Pattern Controller).
    * Il ne contient **aucune logique réseau directe** (sockets).
    * Il possède un `QTimer` (50ms) qui "poll" (interroge) le client réseau pour récupérer les événements en attente.
    * Il convertit les événements bruts (`ServerEvent`) en signaux Qt (`emit roomInfoUpdated`, `emit gameStarted`).

### Flux de Données (Data Flow)
1.  **Action Utilisateur** : Le joueur clique sur "Ready".
2.  **Signal UI** : `RoomDetailsWidget` émet `readyClicked`.
3.  **Controller** : `LobbyController` reçoit le signal et ajoute la commande textuelle dans la queue (`_commands.push("READY_STATUS true")`).
4.  **Update Visuel** : L'interface attend. Le bouton reste grisé.
5.  **Réception Serveur** : Le `LobbyController` reçoit un event `ROOM_UPDATE` via son Timer.
6.  **Rafraîchissement** : `MenuWidget` reçoit les nouvelles données et appelle `setLocalPlayerReady`. Le bouton se débloque et change de couleur.

---

## 2. Lobby - Côté Réseau (LobbyClient)

Cette couche est **agnostique** de l'interface graphique (elle ne connait pas Qt). Elle tourne sur son propre thread pour ne pas bloquer l'UI.

### Architecture Technique
* **`LobbyClient`** : Classe principale.
    * **Thread Réseau** : Utilise `std::thread` pour une boucle de réception infinie (`receiveLoop`).
    * **Cycle de Vie** : Le thread est `join()` dans le destructeur pour éviter les *Segmentation Faults* à la fermeture.
* **Gestion des Événements (The Event Queue)** :
    * Pour éviter les problèmes de concurrence (Race Conditions), le réseau ne modifie pas directement l'UI.
    * Il pousse des événements dans une file Thread-Safe : `std::vector<ServerEvent> _eventQueue`.
    * L'UI vide cette file via `popServerEvents()`.

### Structures de Données (`LobbyStructs.hpp`)

Ces structures sont partagées entre le Network et le Graphic pour éviter les dépendances circulaires.

```cpp
struct PlayerInfo {
    std::string pseudo;
    bool isReady;
};

struct RoomInfo {
    std::string id;
    std::string name;
    int maxPlayers;
    int currentPlayerCount;
    std::vector<PlayerInfo> players;
};
```

### Types d'Événements (ServerEventType)

Le réseau communique avec le contrôleur via ces types :

    ROOM_JOINED : Confirmation d'entrée dans une room.

    ROOM_UPDATE : Changement d'état (nouveau joueur, ready status).

    GAME_START : Le jeu commence (contient le port UDP).

    CHAT_MESSAGE : Nouveau message reçu.

### Commandes Supportées

Le client accepte des commandes textuelles via command_handler :

    "JOIN_ROOM <name>"

    "READY_STATUS <true/false>"

    "LEAVE_ROOM"

    "PRESENCE <pseudo>"
