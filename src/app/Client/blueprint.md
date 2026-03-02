# 📁 Client Structure Overview

This directory is organized into several modules, each handling a specific part of the client application:

```bash
.
├── assets
├── Core
├── Graphic
├── Network
├── Utils
├── main.cpp
└── CMakeLists.txt
```

## Folders

### `assets`
All client resources: textures, sprites, sounds, fonts, and other media.

### `Core`
Core logic of the client application: initialization, main loop, ECS bindings, and high-level control flow.

### `Graphic`
Rendering layer of the client: window management, drawing routines, and graphical abstractions.

### `Network`
Client-side networking: connection to the server, packet handling, and synchronization logic.

### `Utils`
Utility helpers used across the client: helpers, small tools, common functions.

## Files

### `main.cpp`
Entry point of the client executable.

### `CMakeLists.txt`
Build configuration for the client target.