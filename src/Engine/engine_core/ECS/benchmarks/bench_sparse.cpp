// bench_sparse.cpp
// Benchmarks using your current sparse_array-based ECS.

#include <chrono>
#include <iostream>
#include <random>
#include <vector>
#include <algorithm>
#include <numeric>

#include "../Ecs.hpp"
#include "../Components/Transform.hpp"
#include "../Components/Velocity.hpp"

using namespace ecs;

static volatile float sink = 0.0f;

struct Health { int hp; Health(int v=100): hp(v) {} };
struct Mana   { float m; Mana(float v=50.f): m(v) {} };
struct AIState{ int state; AIState(int s=0): state(s) {} };
struct Flags  { uint32_t f; Flags(uint32_t v=0): f(v) {} };

void movement_system(Registry& reg, sparse_array<Transform>& tarr, sparse_array<Velocity>& varr)
{
    for (size_t i = 0; i < tarr.size(); ++i) {
        auto& t = tarr[i];
        auto& v = varr[i];
        if (t.has_value() && v.has_value()) {
            t->x += v->vx;
            t->y += v->vy;
            sink += t->x + t->y;
        }
    }
}

void health_system(Registry& reg, sparse_array<Health>& harr)
{
    for (size_t i = 0; i < harr.size(); ++i) {
        auto& h = harr[i];
        if (h.has_value()) {
            h->hp += 0; // noop but prevents optimization
            sink += h->hp;
        }
    }
}

void ai_system(Registry& reg, sparse_array<AIState>& aarr, sparse_array<Velocity>& varr)
{
    for (size_t i = 0; i < aarr.size(); ++i) {
        auto& a = aarr[i];
        auto& v = varr[i];
        if (a.has_value() && v.has_value()) {
            a->state = (a->state + 1) & 255;
            sink += a->state + v->vx + v->vy;
        }
    }
}

int main(int argc, char** argv)
{
    const char* bench_name = "bench_sparse";
    const size_t entity_count = (argc > 1) ? std::stoull(argv[1]) : 1000000ULL;
    const int ticks = (argc > 2) ? std::stoi(argv[2]) : 50;

    Engine engine;
    World& world = engine.create_world();

    world.register_component<Transform>();
    world.register_component<Velocity>();
    world.register_component<Health>();
    world.register_component<Mana>();
    world.register_component<AIState>();
    world.register_component<Flags>();

    world.add_system<Transform, Velocity>(movement_system);
    world.add_system<Health>(health_system);
    world.add_system<AIState, Velocity>(ai_system);

    // spawn entities
    std::vector<entity> ents;
    ents.reserve(entity_count);
    for (size_t i = 0; i < entity_count; ++i) {
        entity e = world.registry.spawn_entity();
        ents.push_back(e);
        world.registry.emplace_component<Transform>(e, 0.f, 0.f, 0.f, 1.f);
        world.registry.emplace_component<Velocity>(e, 1.f, 0.5f);
        world.registry.emplace_component<Health>(e, 100);
        world.registry.emplace_component<Mana>(e, 50.f);
        world.registry.emplace_component<AIState>(e, 0);
        world.registry.emplace_component<Flags>(e, 0u);
    }

    // create checkerboard holes: delete every other entity
    for (size_t i = 0; i < ents.size(); i += 2) {
        world.registry.kill_entity(ents[i]);
    }

    // warm-up
    engine.run(world, 5);

    auto start = std::chrono::high_resolution_clock::now();
    engine.run(world, 1000);
    auto end = std::chrono::high_resolution_clock::now();

    double total = std::chrono::duration<double>(end - start).count();
    double per_tick = total / ticks;

    int components = 6;
    int systems = 3;

    // CSV: bench,entities,components,systems,ticks,total_seconds,time_per_tick
    std::cout << bench_name << "," << entity_count << "," << components << "," << systems << "," << ticks << "," << total << "," << per_tick << "\n";

    return 0;
}