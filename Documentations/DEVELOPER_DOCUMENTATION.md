# R-Type — Developer Documentation

## Document goals

---

- Give a quick view of the architecture (client, server, engine).
- Explain how to build, run, and debug.
- Describe coding conventions and recommended workflows.

## Logical architecture

---

- Authoritative server (`src/Server`): world simulation, input validation, snapshot and event production.
- Client (`src/Client`): SFML rendering, input capture, input sending, snapshot application.
- Shared engine (`src/Core`, `src/Engine`, etc. planned): ECS, resource system, networking, audio, timers. Shared modules live in `src/` and are used by both client and server.
- Data/cross-cutting (`src/Data`): common structures and utilities.
- Plugins (`Plugins/`): extend content (entities, behaviors) without touching the core.

### Diagram — Logical Architecture

```mermaid
graph TD
    A[Client]:::client -->|Inputs / Render| B[Shared Engine]
    C[Server]:::server -->|Authoritative simulation| B
    B --> D[Data / DTO]
    B --> E[Plugins]

    classDef client fill:#333,stroke:#333,stroke-width:2px;
    classDef server fill:#333,stroke:#333,stroke-width:2px;
```

## Main layout

---

- `CMakeLists.txt`: project root build script.
- `src/Server/`: server entry point and main logic.
- `src/Client/`: client entry point and render loop.
- `src/Data/`: common types (DTO, constants).
- `Documentations/`: this document, PROTOCOL, technical study.
- `Plugins/`: extensible content.
- `builder.sh`: end-to-end build script (vcpkg + CMake).
- `vcpkg/`: vendored deps (SFML, Asio).

## Network flow

---

- Transport: UDP, custom binary protocol (see `Documentations/PROTOCOL.md`).
- Authoritative server: only client inputs are accepted; world state is server-owned.
- Minimal reliability: some messages are reliable (HELLO/WELCOME/EVENT), others are not (INPUT/SNAPSHOT).

### Diagram — Network Flow (TCP + UDP)

```mermaid
sequenceDiagram
    participant Client
    participant Server
    Note over Client,Server: TCP — Reliable control plane
    Client->>Server: Connect / Lobby / Chat / Rooms (JSON)
    Server-->>Client: Acks / Lists / Config (JSON)
    Note over Client,Server: UDP — Realtime data plane
    Client->>Server: Inputs (Binary)
    Server->>Client: Snapshots & Events (Binary)
```

## Build and run

---

- Quick build: `./builder.sh` (bootstrap vcpkg, configure, build client+server).
- Manual build: `cmake -B build -S .` then `cmake --build build --parallel`.
- Expected binaries: `build/src/Server/rtype_server`, `build/src/Client/rtype_client`.
- Run:
- Server: `./rtype_server -v -f config.cfg -p 4242`
- Client: `./rtype_client 127.0.0.1 4242`

## Coding conventions

---

- C++17/20, respect default CMake warnings.
- File naming: PascalCase for classes, snake_case for free utilities.
- Headers guarded with `#pragma once`.
- Prefer `std::unique_ptr` / `std::shared_ptr` over raw pointers.
- No `using namespace` in headers.
- Minimize cross-dependencies; expose narrow interfaces.
- Tests (if added) must be reproducible without external network access.

## Logging and errors

---

- Messages use levels (`debug`, `warning`, `error`, `verbose`).
- User input errors should propagate back to the client via protocol (`ERROR`) and be logged server-side.
- Unhandled exceptions should be caught in `main` (already done) and return code 84.

## Gameplay and ECS guidelines

---

- Entities: players, monsters, missiles, obstacles, bonuses.
- Minimal components: Transform (position/velocity), Renderable, Collider, Health, Lifetime, Weapon.
- Systems: InputSystem (client), Physics/Collision (server), SpawnSystem, ProjectileSystem, RenderSystem (client).
- Snapshots include components needed to rebuild the visible state (position, velocity, hp, state).

![ECS 1](Images/ECS_mental_map.png)
![ECS 2](Images/ECS_networking_logic.png)
![ECS 3](Images/input_logic_thinking.png)

## Time and ticks

---

- The server runs at a fixed `tick_rate` (see `WELCOME`).
- Client inputs are tagged with a target `tick`; the server may reject inputs too old or too far in the future (e.g., window +-2 ticks).
- The client interpolates between snapshots, briefly extrapolates on loss, and applies reliable events to correct.

## Security and robustness

---

- Validate every length and type from the network before reading.
- Keep packet size under 512 bytes (480 recommended payload).
- Silently ignore unknown messages; log them at `debug` for investigation.
- Never trust client positions/velocities: only inputs are consumed.

## Recommended workflow

--- 

- Branch per feature; open small, frequent merge requests.
- Update docs when protocol or architecture changes.
- Before pushing: local build (`cmake --build`) and a quick local server+client run.
- Keep `builder.sh` working for reviewers: no global installs required.

## Short roadmap

---

- Integrate shared ECS systems (core).
- Add a test module (unit or simulated network integration).
- Cover more event types (weapons, bonuses) and formalize them in `PROTOCOL.md`.
- Add desync detection tooling (snapshot counters, world hash).

## Network and Server Logic

### 1. Hybrid Architecture (TCP + UDP)

The project uses a hybrid network architecture to leverage the strengths of both protocols:

* **TCP (Transmission Control Protocol)**: Used for anything that requires absolute reliability.
    * **Usage**: Lobby connection, creating/joining rooms, chat, configuration exchange.
    * **Why**: We cannot afford to lose a "join room" message or have chat messages arrive out of order.
* **UDP (User Datagram Protocol)**: Used for real-time gameplay.
    * **Usage**: Sending player inputs, updating entity positions, shooting.
    * **Why**: Speed is prioritized over reliability. If a position packet is lost, the next one will arrive a few milliseconds later. TCP's retransmission mechanism would introduce too much latency (lag).

![Network Logic](Images/Network_logic.png)

### 2. Server Side (`src/Tools/Network/ServerNetworkService`)

The server is built around the **Asio** library (asynchronous mode).

#### Key Components

1. **`NetworkServer`**:
    * The low-level orchestrator. It owns the `asio::io_context` that manages the event loop.
    * Listens on a TCP port for new connections (`startAccept`).
    * Manages a single UDP socket to receive game packets from all clients.

2. **`ClientSession` (TCP)**:
    * Created for each client connecting via TCP.
    * Handles asynchronous reading in two steps:
        1. **Header** (4 bytes): Contains the message size.
        2. **Body**: The message content + CRC32.
    * Uses `std::enable_shared_from_this` to ensure the session object is not destroyed while asynchronous operations (read/write) are ongoing.

3. **`LobbyServer` (`src/Tools/Network/Lobby`)**:
    * The logical layer above the network.
    * Maintains the list of connected players (`Player`) and rooms (`Room`).
    * Parses JSON messages for lobby actions (create a room, list rooms).

4. **`Room`**:
    * Represents an ongoing game session.
    * Isolates players within the same session.
    * (Future evolution) Could run its own game loop (ECS) and broadcast game states via UDP to connected players.

### 3. Client Side (`src/Tools/Network/ClientNetworkService`)

The client has a `NetworkClient` class that mirrors the server:
* **TCP Connection**: Connects to the Lobby to navigate menus.
* **UDP Setup**: Opens a local UDP port and communicates it to the server to establish the game channel ("handshake").

### 4. Serialization and Protocol

The project uses two data formats depending on the context:

* **Binary (Gameplay)**:
    * Uses `Serializer` to transform C++ structures (`Message`) into `std::vector<uint8_t>`.
    * Compact and fast to parse.
    * Structure: `[Size (4 bytes)] [Payload (N bytes)] [CRC32 (4 bytes)]`.
* **JSON (Lobby)**:
    * Uses `nlohmann::json`.
    * Allows complex and readable structures for managing rooms (e.g., list of players with names, IDs, statuses).

### 5. Data Flow (Workflow)

1. **Connection**: The Client connects via TCP to the Server. A `ClientSession` is created.
2. **Lobby**: The Client sends a JSON "ListRooms" request. The Server responds in JSON.
3. **Gameplay**:
    * The Client joins a Room.
    * The game starts.
    * The Client begins sending inputs via UDP (`InputPacket`).
    * The Server (via the Room's ECS) updates the world and sends snapshots back via UDP (`StatePacket`).

### Diagram — Gameplay Data Workflow

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Server (TCP)
    participant R as Room (UDP)

    C->>S: Connect (TCP)
    C->>S: ListRooms (JSON)
    S-->>C: Rooms List (JSON)
    C->>S: JoinRoom (JSON)
    S-->>C: Room Ready (UDP port)

    loop Gameplay
        C->>R: InputPacket (Binary)
        R->>C: StatePacket (Binary)
    end
