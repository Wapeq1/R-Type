# 📁 Engine Structure Overview

This directory contains the core engine modules used by both the client and the server. Each module focuses on a specific part of the ECS-based architecture.

```bash
.
├── engine_core
├── engine_network
└── engine_render
```

## Folders

### `engine_core`
Implements the core of the ECS: entity management, component storage, system execution, and internal engine utilities.

### `engine_network`
Provides the networking layer of the engine: packet structures, serialization, communication helpers, and shared network logic used by both client and server.

### `engine_render`
Handles the rendering abstraction layer: render systems, drawable components, and utilities for graphical output.
