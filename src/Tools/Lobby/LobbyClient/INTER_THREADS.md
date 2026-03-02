# Communication Graphique ↔ Client Networking

Ce module décrit comment le **thread graphique** envoie des commandes haut-niveau  
au **thread client réseau** qui traduit ces commandes en messages du protocole (0x01, 0x02, …).  
Les deux threads communiquent via une file de commandes, un dispatcher ou un handler interne.

---

## Architecture générale

- **Thread Graphique (UI)**
  - Récupère les actions de l’utilisateur (boutons, inputs).
  - Transforme l’intention utilisateur en **commandes symboliques**.
  - Envoie la commande au thread client via une queue thread-safe.

- **Thread Client (Networking)**
  - Reçoit la commande.
  - La traduit en **message protocole**.
  - Envoie l'opcode correspondant au serveur.
  - Gère les callbacks et les événements réseau.

---

## Correspondance Commandes UI → Actions Réseau

| Commande UI                 | Action interne                                         | Envoi réseau |
|-----------------------------|--------------------------------------------------------|--------------|
| `SHUTDOWN`                  | Fermeture du client                                    | `shutdown()` |
| `NAME [name]`               | Envoi du pseudo                                        | `send_presence(name)` → `0x01` |
| `ROOMS_LIST`                | Demande la liste des rooms                             | `send_roomlist_request()` → `0x04` |
| `JOIN_ROOM [lobby_name]`    | Rejoindre une room                                     | `send_join_room_request(id)` → `0x05` |
| `ROOM_CREATION`             | Demande la liste des jeux                              | `send_games_list_request()` → `0x02` |
| `ROOM_CREATE [max_player] [lobby_name]` | Création de room                             | `send_room_creation(max, name, game_id)` → `0x03` |
| `LEAVE_ROOM`                | Quitter la room                                        | `send_leave_room_request()` → `0x06` |
| `UN/READY`                  | Toggle ready                                           | `send_toggle_ready_request()` → `0x07` |

---

## API exposée par le thread client

Le thread graphique n'envoie que des commandes haut-niveau ; il n'accède pas aux opcodes :

- `void shutdown();`
- `void command_handler(std::string cmd, std::vector<std::string> args);`
- `void send_presence(std::string username);`
- `void send_games_list_request();`
- `void send_room_creation(int max_players, std::string room_name, int game_id);`
- `void send_roomlist_request();`
- `void send_join_room_request(int room_id);`
- `void send_leave_room_request();`
- `void send_toggle_ready_request();`
- `void send_assets_status();`
- `void send_game_start_request();`
- `void send_chat_message(const std::string &message);`
- `void send_liveness_ping();`

---

## Schéma de flux simplifié

```
[UI Thread]
└─ détecte action utilisateur
└─ command_handler(cmd, args)
└─ push commande → queue thread-safe
↓
[Client Thread]
└─ pop commande
└─ conversion → opcode protocole
└─ envoi TCP/UDP au serveur
```

---

## Remarques d'implémentation (brefs)

- Utiliser une **queue** protégée par mutex + condition variable ou une structure lock-free si besoin de haute performance.
- Prévoir un **timeout** et un mécanisme de retry pour les envois réseau.
- Centraliser la transformation commande→opcode dans un unique module (ex : `CommandDispatcher`) pour faciliter les tests.
- Loguer les commandes reçues et les réponses serveur pour faciliter le débogage.
