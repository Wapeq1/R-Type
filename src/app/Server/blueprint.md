# 📁 Server Structure Overview

This directory contains the server-side logic of the project, split into clear modules handling networking, core systems, and utilities.

```bash
.
├── CMakeLists.txt
├── Core
├── main.cpp
├── Network
└── Utils
```

## Folders

### `Core`
Contains the core server logic: game session management, ECS systems used on the server, and main control flow.

### `Network`
Handles all server-side networking: client connections, packet routing, synchronization, and message dispatch.

### `Utils`
Utility helpers for the server: shared tools, common functions, and small reusable modules.

## Files

### `main.cpp`
Entry point of the server executable.

### `CMakeLists.txt`
Build configuration for the server target.
