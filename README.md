# R-Type — Networked Multiplayer Shoot'em Up

A custom-made C++ game engine powering a modern remake of the 90's classic.

## Overview

R-Type is a horizontal shoot'em up where players fight waves of Bydos in space.
This project delivers a multithreaded authoritative server, a graphical client, and a reusable C++ game engine.

## Project Structure

* `src/app/Server` — Game logic, networking, world simulation (`rtype_server`)
* `src/app/Client` — Rendering, inputs, client-side prediction (`rtype_client`)
* `src/Engine` — ECS core library (shared by client/server)
* `src/Tools/Network/Lobby/LobbyClient` — Qt lobby UI (separate binary)
* `Plugins/` — Extensible content (entities, behaviors)
* `Games/` — Game data and experiments
* `Documentations/` — Protocol, technical study, developer guide
* `builder.sh` — One-shot bootstrap (vcpkg + CMake)
* `run.sh` — Helper to launch server/client/lobby together
* `external/vcpkg` — Vendored dependencies
* `tests_network/` — Ad-hoc network/integration test harness (Makefile)

## Features

* Multiplayer using a binary UDP protocol
* Authoritative server
* Crash-resistant logic
* Timer-based gameplay
* Starfield background, monsters, missiles, obstacles
* Up to 4 players per game
* Modular game engine subsystems

## Technologies

### Programming Language

* C++17/20

### Build System

* CMake

### Package Manager

* **vcpkg (integrated locally in the repository)**
  → No global installation required

### External Libraries

* **SFML** — Rendering, windowing, audio, networking
* **Asio (standalone)** — Asynchronous networking

### Supported Operating Systems

* Linux
* macOS (Intel & ARM)
* Windows

## Build Instructions

The project uses a **self-contained local vcpkg setup**. No global installs required.

### Quick build (recommended)

```bash
./builder.sh
```

This script will:

* Bootstrap vcpkg automatically (if needed)
* Install SFML, Asio and Qt (prompts to use system Qt on Linux if desired)
* Ask macOS users for the vcpkg triplet (arm64/x64) if not preset
* Configure CMake and build both the client and the server (Release)

Environment overrides:

* `QT_USE_SYSTEM=1` — Use system Qt6 instead of vcpkg Qt (Linux)
* `VCPKG_TARGET_TRIPLET=<triplet>` — Force a triplet (e.g., `arm64-osx`, `x64-linux`, `x64-windows`)

After completion, binaries are located in (single-config generators may place binaries directly under the target folders):

```
build/src/Client/
build/src/Server/
build/src/Tools/Network/Lobby/LobbyClient/
```

### Manual build (alternative)

```bash
cmake -B build -S . \
  -DCMAKE_TOOLCHAIN_FILE=external/vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_TARGET_TRIPLET=<triplet> \
  [-DQt6_DIR=<path to system Qt6 cmake>]
cmake --build build --parallel
```

---

## Usage

### Using the helper script (after build)

```bash
./run.sh [all|server|client|lobby]
```

Defaults:

* Mode `all` launches server (background), then lobby client.
* Default server port: `8080` (override with `R_TYPE_SERVER_PORT=<port>`).
* Discovers vcpkg install under `external/vcpkg/installed/<triplet>` automatically.

### Direct binaries

#### Start the server

```bash
./rtype_server -f <file> -p <port> [OPTIONS]
```

Server options:

* `-d` / `--debug`   — Enable debug logs
* `-w` / `--warning` — Enable warning logs
* `-e` / `--error`   — Show only errors
* `-v` / `--verbose` — All logs
* `-f [FILE]`        — Load a configuration file
* `-p [PORT]`        — Override default port

Example:

```bash
./rtype_server -v -f config.json -p 4242
```

### Start the client

```bash
./rtype_client <server_ip> <port>
```

---

## Networking Protocol

The game uses a **custom binary UDP protocol** supporting:

* Player input events
* Entity synchronization
* Monster and missile updates
* Snapshot streaming
* Protection against malformed packets

See full specification in:
`Documentations/PROTOCOL.md`
`Documentations/RTLP_PROTOCOL.txt`

---

## Documentation

* `Documentations/PROTOCOL.md` — Binary network protocol
* `Documentations/DEVELOPER_DOCUMENTATION.md` — Architecture diagrams, contribution rules
* `Documentations/TECHNICAL_STUDY.md` — Justification of technical choices
* `Documentations/ADR_GRAPHIC.md` — Graphics/lobby design decisions
* `Documentations/LOBBY_ARCHITECTURE.md` — Qt Lobby architecture (GUI & Network layers)
* `Documentations/RTYPE_GAME.md` — Rtype technical documentation

---

## Advanced Tracks (Part 2)

* Advanced engine architecture
* Advanced networking (prediction, rollback, lag compensation)
* Advanced gameplay (bosses, weapons, tools)

---

## Authors

**Team Clochette**
