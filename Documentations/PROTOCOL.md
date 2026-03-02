# R-Type Lobby Protocol (RTLP) - Developer Documentation

Cette documentation décrit le protocole **RTLP** utilisé pour la
communication entre le client et le serveur dans le lobby du jeu
R-Type. Elle est destinée aux développeurs de l’équipe pour
comprendre les messages, leur structure et les codes d’erreur.

---

## 1. Client-to-Server Messages

ID | Name | Payload | Description
---|------|---------|------------
0x01 | PRESENCE | `{ "pseudo": "..."}` | Annonce le client au serveur.
0x02 | REQUEST_GAMES_LIST | `NULL` | Demande la liste des jeux.
0x03 | CREATE_ROOM | `{ "max_players": N, "lobby_name": "...", "game_id": 42}` | Crée une nouvelle salle.
0x04 | REQUEST_ROOMS_LIST | `NULL` | Demande la liste des salles.
0x05 | JOIN_ROOM | `{ "room_id": "..." }` | Rejoindre une salle existante.
0x06 | LEAVE_ROOM | `NULL` | Quitter la salle actuelle.
0x07 | READY_STATUS | `{ "ready": true/false }` | Indique l’état de readiness.
0x08 | ASSETS_STATUS | `{ "status": "OK"/"KO", "missing": [...] }` | Vérifie la disponibilité des assets.
0x09 | GAME_START_OK | `NULL` | Confirme le lancement du jeu.
0x0A | CHAT_MESSAGE | `{ "msg": "..." }` | Envoie un message de chat.
0x0B | QUIT | `NULL` | Message to disconnect from the server.
0x0C | LIVE | `NULL` | Heartbeat pour signaler la vie du client.

---

## 2. Client-to-Server Error Codes

Code | Name | Description
-----|------|------------
0xE0 | INVALID_MESSAGE | Message malformé ou invalide.
0xE1 | UNAUTHORIZED | Le client n’a pas la permission.
0xE2 | ROOM_NOT_FOUND | La salle spécifiée n’existe pas.
0xE3 | ROOM_FULL | La salle est pleine.
0xE4 | ALREADY_IN_ROOM | Le client est déjà dans une salle.
0xE5 | NOT_IN_ROOM | Le client n’est dans aucune salle.
0xE6 | GAME_NOT_FOUND | Le jeu spécifié n’existe pas.
0xE7 | INVALID_PSEUDO | Pseudo invalide ou déjà utilisé.
0xE8 | ROOM_CREATION_FAILED | Impossible de créer la salle.
0xE9 | RATE_LIMIT_EXCEEDED | Trop de requêtes envoyées trop rapidement.
0xEA | SERVER_ERROR | Erreur interne du serveur.

---

## 3. Server-to-Client Messages

ID | Name | Payload | Description
---|------|---------|------------
0x20 | PRESENCE_ACK | `{ "client_id": "...", "pseudo": "..." }` | Confirme la connexion du client.
0x21 | GAMES_LIST | `{ "games": [{ "id": N, "name": "..."}, ...] }` | Liste des jeux disponibles.
0x22 | ROOMS_LIST | `{ "rooms": [{ "room_id": "...", "lobby_name": "...", "game_id": N, "players": N, "max_players": N }, ...] }` | Liste des salles disponibles.
0x23 | ROOM_CREATED | `{ "room_id": "...", "lobby_name": "...", "game_id": N}` | Confirme la création d’une salle.
0x24 | ROOM_UPDATE | `{ "room_id": "...", "lobby_name": "...", "game_id": N, "players": [{ "pseudo": "...", "ready": true/false }, ...], "max_players": N, "event": "joined"/"left"/"updated" }` | Mise à jour de l’état de la salle.
0x25 | JOIN_ROOM_ACK | `NULL` | Confirme l’entrée dans la salle.
0x26 | LEAVE_ROOM_ACK | `NULL` | Confirme la sortie de la salle.
0x27 | ASSETS_REQUEST | `{ "required": [...] }` | Demande de vérification des assets.
0x28 | SEND_ASSETS | `{ "filepath": "..." }` | Envoie un asset au client.
0x29 | GAME_START | `{ "port": N }` | Redirige le client vers le jeu (UDP).
0x2A | CHAT_MESSAGE | `{ "pseudo": "...", "msg": "..." }` | Diffusion d’un message de chat.
0x2B | QUIT_ACK | `NULL` | Message to Acknowledge the quit command and disconnect the client from the server.
0x2C | LIVE_ACK | `NULL` | ACK du heartbeat.
0x2D | ERROR | `{ "code": "0xEX", "message": "..." }` | Notifie d’une erreur.

---

## 4. Server-to-Client Error Codes

Code | Name | Description
-----|------|------------
0xE0 | INVALID_MESSAGE | Message malformé ou invalide.
0xE1 | UNAUTHORIZED | Le client n’a pas la permission.
0xE2 | ROOM_NOT_FOUND | La salle spécifiée n’existe pas.
0xE3 | ROOM_FULL | La salle est pleine.
0xE4 | ALREADY_IN_ROOM | Le client est déjà dans une salle.
0xE5 | NOT_IN_ROOM | Le client n’est dans aucune salle.
0xE6 | GAME_NOT_FOUND | Le jeu spécifié n’existe pas.
0xE7 | INVALID_PSEUDO | Pseudo invalide ou déjà utilisé.
0xE8 | ROOM_CREATION_FAILED | Impossible de créer la salle.
0xE9 | RATE_LIMIT_EXCEEDED | Trop de requêtes envoyées trop rapidement.
0xEA | SERVER_ERROR | Erreur interne du serveur.

---

> ⚠️ Note : Le payload de chaque message est encodé en **UTF-8 JSON** et
> transporté dans le wrapper `length + payload + CRC32`. Cette
> documentation se concentre uniquement sur les messages et leur
> structure pour l’équipe de développement.
