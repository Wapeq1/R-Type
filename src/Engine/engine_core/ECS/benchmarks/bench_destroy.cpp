// bench_destroy.cpp
// Measure destroy (kill_entity) performance in a checkerboard pattern.

#include <chrono>
#include <iostream>
#include <vector>

#include "../Ecs.hpp"
using namespace ecs;

struct Health { int hp; Health(int v=100): hp(v) {} };
struct Mana   { float m; Mana(float v=50.f): m(v) {} };
struct AIState{ int state; AIState(int s=0): state(s) {} };
struct Flags  { uint32_t f; Flags(uint32_t v=0): f(v) {} };

int main(int argc, char** argv)
{
    const char* bench_name = "bench_destroy";
    const size_t entity_count = (argc > 1) ? std::stoull(argv[1]) : 1000000ULL;

    Engine engine;
    World& world = engine.create_world();

    world.register_component<Transform>();
    world.register_component<Velocity>();
    world.register_component<Health>();
    world.register_component<Mana>();
    world.register_component<AIState>();
    world.register_component<Flags>();

    std::vector<entity> ents;
    ents.reserve(entity_count);
    for (size_t i = 0; i < entity_count; ++i) {
        entity e = world.registry.spawn_entity();
        ents.push_back(e);
        world.registry.emplace_component<Transform>(e, 0.f, 0.f);
        world.registry.emplace_component<Velocity>(e, 1.f, 0.5f);
        world.registry.emplace_component<Health>(e, 100);
        world.registry.emplace_component<Mana>(e, 50.f);
        world.registry.emplace_component<AIState>(e, 0);
        world.registry.emplace_component<Flags>(e, 0u);
    }

    auto start = std::chrono::high_resolution_clock::now();

    // delete every other entity
    for (size_t i = 0; i < ents.size(); i += 2) {
        world.registry.kill_entity(ents[i]);
    }

    auto end = std::chrono::high_resolution_clock::now();
    double total = std::chrono::duration<double>(end - start).count();

    int components = 6;
    int systems = 0;
    int ticks = 0;

    std::cout << bench_name << "," << entity_count << "," << components << "," << systems << "," << ticks << "," << total << "," << 0.0 << "\n";

    return 0;
}