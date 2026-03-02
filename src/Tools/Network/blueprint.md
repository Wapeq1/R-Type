# 📁 Engine Network Module Overview

This directory contains the engine’s networking layer, providing services for both client and server communication, along with shared message definitions and serialization utilities.

```bash
.
├── ClientNetworkService
├── ServerNetworkService
├── Serializer
├── NetworkStruct.hpp
└── blueprint.md
```

## Components

### `ClientNetworkService`
Contains the `NetworkClient` class which manages the client-side networking.
- **TCP**: Used for reliable communication (Lobby, connection management).
- **UDP**: Used for fast, real-time communication (Gameplay).
- **Features**: Asynchronous I/O using ASIO, thread-safe message queues.

### `ServerNetworkService`
Contains the `NetworkServer` class which manages the server-side networking.
- **TCP**: Accepts client connections and handles reliable messaging.
- **UDP**: Receives and sends gameplay packets.
- **Features**: Multi-threaded I/O context, client management, heartbeat mechanism.

### `Serializer`
Provides the `MessageSerializer` class for encoding and decoding messages.
- **Serialization**: Converts `Message` structs into byte vectors with length prefixes and CRC32 checksums.
- **Deserialization**: Reconstructs `Message` structs from byte streams, validating integrity via CRC32.

### `NetworkStruct.hpp`
Defines the shared `Message` structure used across the network.
- **Structure**: Length (4 bytes), Payload (variable), CRC (4 bytes).
