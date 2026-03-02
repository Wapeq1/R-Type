# ECS Engine Documentation  
### Version 1.0  
### For Game Developers Using This Engine

---

## Table of Contents

1. [Introduction](#1-introduction)
2. [How the ECS Works](#2-how-the-ecs-works)
3. [Creating Components](#3-creating-components)
4. [Creating Systems](#4-creating-systems)
5. [Creating Worlds](#5-creating-worlds)
6. [Running a Game](#6-running-a-game)
7. [Networking (Replication, Prediction, Interpolation)](#7-networking-replication-prediction-interpolation)
8. [Native Components](#8-native-components)
9. [Native Systems](#9-native-systems)
10. [Full Example](#10-full-example)

---

# 1. Introduction

This engine uses an Entity–Component–System (ECS) architecture.

- **Entities** are lightweight IDs.  
- **Components** are pure data.  
- **Systems** are logic functions executed every frame.  

The ECS is designed to be:

- Efficient  
- Deterministic  
- Network-friendly  
- Game-agnostic  
- Modular  

As a game developer, you will:

- Define custom components  
- Define custom systems  
- Spawn entities  
- Configure world state  
- Delegate execution to the engine  

---

# 2. How the ECS Works

## 2.1 Entities

Entities are simple objects containing only an ID.

Create entities through the registry:

```cpp
entity player = world.registry.spawn_entity();
```

## 2.2 Components

Components are structs/classes that store only data.

Example:

```cpp
struct Health {
    int value;
};
```

Attach a component to an entity:

```cpp
world.registry.emplace_component<Health>(player, 100);
```

## 2.3 Systems

A system is a function of the form:

```
void system(Registry&, sparse_array<Component1>&, sparse_array<Component2>&, ...);
```

Example:

```cpp
void movement_system(
    Registry& reg,
    sparse_array<Transform>& transforms,
    sparse_array<Velocity>& velocities)
{
    for (size_t i = 0; i < transforms.size(); ++i) {
        if (transforms[i] && velocities[i]) {
            transforms[i]->x += velocities[i]->vx;
            transforms[i]->y += velocities[i]->vy;
        }
    }
}
```

Register a system:

```cpp
world.add_system<Transform, Velocity>(movement_system);
```

Every frame:

```
world.update() → registry.run_systems()
```

---

# 3. Creating Components

A component must contain only data.

Example:

```cpp
struct Transform {
    float x, y;
    Transform(float x=0, float y=0) : x(x), y(y) {}
};
```

Optional (recommended): serialization if used for networking.

```cpp
void serialize(Stream& s) const {
    s.write(x);
    s.write(y);
}
void deserialize(Stream& s) {
    x = s.read<float>();
    y = s.read<float>();
}
```

---

# 4. Creating Systems

A system is any function that:

- Takes a registry  
- Takes one or more component arrays  
- Iterates over entities that hold those components  

Example:

```cpp
world.add_system<Health, Transform>(damage_system);
```

Systems run automatically each frame.

---

# 5. Creating Worlds

A world contains:

- A registry  
- A list of systems  

Create a world:

```cpp
World& world = engine.create_world();
```

Set up world state:

```cpp
world.register_component<Transform>();
world.register_component<Velocity>();
world.add_system<Transform, Velocity>(movement_system);

entity player = world.registry.spawn_entity();
world.registry.emplace_component<Transform>(player, 0, 0);
world.registry.emplace_component<Velocity>(player, 1, 0);
```

---

# 6. Running a Game

The engine runs the loop:

```cpp
engine.run(world);
```

Each frame:

```
world.update()
    → registry.run_systems()
```

Game code itself does not implement a game loop.

---

# 7. Networking Overview

## 7.1 Server World

Runs:

- Full game logic  
- Physics  
- AI  
- Authoritative movement  
- ReplicationSystem (snapshot → clients)  

## 7.2 Client World

Runs:

- InputSystem  
- PredictionSystem  
- ReconciliationSystem  
- InterpolationSystem  
- RenderSystem  
- ReplicationApplySystem  

## 7.3 NetworkReplicated Component

Attach to entities that must be synchronized:

```cpp
world.registry.emplace_component<NetworkReplicated>(
    entity, net_id, mask, owned_by_client
);
```

The engine handles:

- Serialization  
- Snapshot sending  
- Snapshot application  
- Prediction  
- Reconciliation  

Game code does not handle networking.

---

# 8. Native Components

Provided by the engine:

- Transform  
- Velocity  
- Collider  
- Lifetime  
- Renderable  
- Input (client-only)  
- NetworkReplicated  

Also recommended:

- Tag components (PlayerTag, EnemyTag, BulletTag)

---

# 9. Native Systems

### Shared (client + server)

- MovementSystem  
- LifetimeSystem  
- CollisionSystem  

### Server-only

- PhysicsSystem  
- Combat/GameLogicSystem  
- ReplicationSystem  

### Client-only

- InputSystem  
- PredictionSystem  
- ReconciliationSystem  
- InterpolationSystem  
- RenderSystem  

---

# 10. Full Example

```cpp
class MyGame {
public:
    void setup(World& world) {

        world.register_component<PlayerTag>();
        world.register_component<Transform>();
        world.register_component<Velocity>();
        world.register_component<NetworkReplicated>();

        world.add_system<Transform, Velocity>(movement_system);

        entity player = world.registry.spawn_entity();

        world.registry.emplace_component<PlayerTag>(player);
        world.registry.emplace_component<Transform>(player, 0, 0);
        world.registry.emplace_component<Velocity>(player, 1, 0);
        world.registry.emplace_component<NetworkReplicated>(
            player, 42, REPL_TRANSFORM, true
        );
    }
};
```
