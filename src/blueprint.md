# 📁 Project Structure Overview

This directory is organized into four main modules, each with a clear responsibility inside the project architecture:

```bash
.
├── app
├── Engine
├── Games
└── Tools
```

## Main Folders

### `app`
Contains the project executables.  
- **Client**: handles the game client, user interface, and server communication.  
- **Server**: manages the server, game sessions, connections, and network logic.

### `Engine`
Holds the game engine and its main components.  
- **engine_core**: core engine, ECS management, systems, and components.  
- **engine_network**: network communication between clients and server.  
- **engine_render**: graphics rendering and display.

### `Games`
Contains the games built on top of the ECS.  
- **rtype**: specific implementation of the R-Type game.
- **[OTHER]**: specific implementation of the [OTHER] game.

### `Tools`
Auxiliary tools used in the project.  
- **Libso**: shared libraries and reusable modules.  
- **Log**: logging and event tracking for the engine or games.

## Network Architecture

### Server
- **TCP (Lobby)**: Asynchronous handling of client connections and lobby management. Uses `asio` async methods to ensure the server remains responsive to multiple clients simultaneously.
- **UDP (Gameplay)**: Asynchronous high-frequency state updates for the game loop.
- **Concurrency**: Network I/O is managed by a dedicated `asio::io_context` thread, decoupling network processing from the main game logic.
