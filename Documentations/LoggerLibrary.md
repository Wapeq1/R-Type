# Documentation de la librairie Logger (Tools/Log)

Cette documentation décrit le système de logs: modes (Terminal/Fichier/Aucun), niveaux (ERROR/WARNING/DEBUG), types de messages, configuration et utilisation.

- Localisation: `src/Tools/Log/`
  - `Logger.hpp` / `Logger.cpp`: implémentation du Logger (singleton)
  - `LoggerEnums.hpp`: modes, niveaux et types de log

## Objectifs
- Centraliser l’affichage et la persistance des logs.
- Activer dynamiquement les niveaux à afficher.
- Fournir des messages structurés et formatés avec paramètres `{}`.

## Concepts
- Singleton: `System::Logger::instance()`
- Modes (`LogMode`):
  - `TERMINAL`: écrit sur stdout.
  - `FILE`: écrit dans un fichier `log/log_YYYY-MM-DD_HH-MM-SS.txt`.
  - `NONE`: désactivé.
- Niveaux (`LogLevel`): `L_ERROR`, `L_WARNING`, `L_DEBUG`.
- Types (`LogType`): Catégorisés par niveau via valeurs numériques. Voir `LoggerEnums.hpp`.

## Initialisation
- `initLogger(LogMode mode)`: configure le mode, initialise les messages, nettoie l’ensemble des niveaux affichés, et prépare le fichier si nécessaire.
- Pour écrire des logs, il faut activer au moins un niveau avec `addToDisplay(...)`.

### Exemple d’initialisation
```cpp
#include "Tools/Log/Logger.hpp"
#include "Tools/Log/LoggerEnums.hpp"

using namespace System;

int main() {
  auto &log = Logger::instance();
  log.initLogger(LogMode::TERMINAL);          // ou LogMode::FILE
  log.addToDisplay(LogLevel::L_ERROR);
  log.addToDisplay(LogLevel::L_WARNING);
  log.addToDisplay(LogLevel::L_DEBUG);

  log.log(LogType::CORE_STARTED);
  log.log(LogType::ENTITIES_LOADED, 42);
  log.log(LogType::CLIENT_CONNECTED, "#1234");

  return 0;
}
```

## API principale (Logger)
- `initLogger(LogMode mode)`: initialisation.
- `setLogMode(LogMode mode)`, `getLogMode() const`.
- Niveaux:
  - `addToDisplay(LogLevel level)`
  - `removeToDisplay(LogLevel level)`
  - `addAllLevelsToDisplay()` / `removeAllLevelsToDisplay()`
  - `getLogLevels() -> std::vector<std::string>` (pour inspection)
- Logging:
  - `template <typename... Args> void log(LogType type, Args&&... args)`
    - Ignore si le type n’est pas activé (niveau non affiché) ou si le type n’existe pas.
    - Formate le message associé en remplaçant séquentiellement les `{}` par les `args` via `ostringstream`.
    - Écrit soit dans le fichier soit sur stdout selon `LogMode`.

## Mappage Niveaux ↔ Types
- `ERROR` (valeur ≤ 0): erreurs critiques: `CORE_RUNNING_FAILED`, `PARSING_FAILED`, `LOG_FILE_OPENING_FAILED`, etc.
- `WARNING` (valeur ≤ 100): incidents non critiques: `CLIENT_CONNECTION_FAILED`, `TCP_CONNECT_ERROR`, `UDP_SETUP_ERROR`, `CRC_ERROR`, etc.
- `DEBUG` (valeur > 100): informations de suivi: `CORE_STARTED`, `SERVER_STARTED`, `MESSAGE_RECEIVED`, `CLIENT_SESSION_*`, etc.

## Messages formatés
- Les modèles sont définis dans `Logger::initiateMessages()`.
- Exemple: `"[ERROR] [ClientSession] Send error: {}."` → `log(LogType::CLIENT_SESSION_SEND_ERROR, ec.message());`
- Remplacement des `{}`: ordre des arguments, pas de nommage.

## Mode Fichier
- À l’initialisation en `FILE`:
  - Création automatique du dossier `log/` si absent.
  - Génération du chemin: `log/log_YYYY-MM-DD_HH-MM-SS.txt`.
  - Ouverture et écriture des logs, avec messages `LOG_FILE_OPENED` / `LOG_FILE_OPENING_FAILED`.

### Exemple mode fichier
```cpp
auto &log = System::Logger::instance();
log.initLogger(System::LogMode::FILE);
log.addAllLevelsToDisplay();
log.log(System::LogType::LOG_FILE_OPENED);
log.log(System::LogType::SERVER_STARTED);
```

## Utilisation dans un service réseau
```cpp
void onClientConnect(const std::string &id) {
  auto &log = System::Logger::instance();
  log.log(System::LogType::CLIENT_CONNECTED, id);
}

void onTcpError(const std::string &err) {
  auto &log = System::Logger::instance();
  log.log(System::LogType::TCP_CONNECT_ERROR, err);
}

void onMessage(const std::string &from, const std::string &hex) {
  auto &log = System::Logger::instance();
  log.log(System::LogType::MESSAGE_RECEIVED, from, hex);
}
```

## Bonnes pratiques
- Appeler `initLogger()` une seule fois au démarrage du programme.
- Activer seulement les niveaux utiles pour éviter le bruit (`addToDisplay`).
- Utiliser des messages existants (`LogType`) pour rester cohérent.
- Éviter les traitements lourds entre `log()` et la suite du flux.

## Dépannage
- Rien ne s’affiche: vérifier que des niveaux sont activés (`addToDisplay`), et que le `LogType` existe.
- Fichier non créé: vérifier permissions du dossier `log/` et le message `LOG_FILE_OPENING_FAILED`.
- Format incorrect: vérifier le nombre d’arguments correspond aux `{}`.

## Référence des types (extrait)
- ERROR: `CORE_RUNNING_FAILED`, `PARSING_FAILED`, `LOG_FILE_OPENING_FAILED`, `SERVER_STARTING_FAILED`, `GAME_STARTING_FAILED`, `GRAPHIC_STARTING_FAILED`, `CLIENT_SESSION_SEND_ERROR`, `CLIENT_SESSION_READ_HEADER_ERROR`, `CLIENT_SESSION_READ_BODY_ERROR`.
- WARNING: `ENTITY_SPAWN_FAILED`, `ENTITY_DYING_FAILED`, `CLIENT_CONNECTION_FAILED`, `TCP_CONNECT_ERROR`, `UDP_SETUP_ERROR`, `PLAYER_SPAWN_FAILED`, `PLAYER_DYING_FAILED`, `RECEPTION_ERROR`, `SENDING_ERROR`, `SOCKET_CLOSE_ERROR`, `SOCKET_SHUTDOWN_ERROR`, `CRC_ERROR`.
- DEBUG: `PARSING_DONE`, `ENTITIES_LOADED`, `CORE_STARTED`, `CORE_STOPPED`, `LOG_FILE_OPENED`, `LOG_FILE_CLOSED`, `CLIENT_CONNECTED`, `CLIENT_DISCONNECTED`, `SERVER_FULL`, `SERVER_STARTED`, `SERVER_ENDED`, `MESSAGE_RECEIVED`, `MESSAGE_SENDED`, `PACKET_RECEIVED`, `GAME_STARTED`, `GAME_ENDED`, `GRAPHIC_STARTED`, `GRAPHIC_ENDED`, `ENTITY_SPAWNED`, `ENTITY_DIED`, `PLAYER_SPAWNED`, `PLAYER_DIED`, `CLIENT_SESSION_CREATED`, `CLIENT_SESSION_CLOSED`, `CLIENT_SESSION_MESSAGE_SENT`, `CLIENT_SESSION_MESSAGE_RECEIVED`.
