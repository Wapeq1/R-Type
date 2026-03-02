// bench_random_access.cpp
// Iterate components in a randomized order to stress cache locality.

#include <chrono>
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>

#include "../Ecs.hpp"
using namespace ecs;

static volatile float sink = 0.0f;

struct Health { int hp; Health(int v=100): hp(v) {} };
struct Mana   { float m; Mana(float v=50.f): m(v) {} };
struct AIState{ int state; AIState(int s=0): state(s) {} };
struct Flags  { uint32_t f; Flags(uint32_t v=0): f(v) {} };

void movement_system_random(Registry& reg, sparse_array<Transform>& tarr, sparse_array<Velocity>& varr, const std::vector<size_t>& order)
{
    for (size_t idx : order) {
        if (idx >= tarr.size()) continue;
        auto& t = tarr[idx];
        auto& v = varr[idx];
        if (t.has_value() && v.has_value()) {
            t->x += v->vx;
            t->y += v->vy;
            sink += t->x + t->y;
        }
    }
}

int main(int argc, char** argv)
{
    const char* bench_name = "bench_random_access";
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

    // system registration (empty, we're using manual random access)
    world.add_system<Transform, Velocity>([](Registry& r, sparse_array<Transform>& t, sparse_array<Velocity>& v){ /* noop */ });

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

    // checkerboard delete: remove every other entity
    for (size_t i = 0; i < ents.size(); i += 2) world.registry.kill_entity(ents[i]);

    // build random order of indices that remain (odd indices)
    std::vector<size_t> order;
    order.reserve(entity_count/2);
    for (size_t i = 1; i < entity_count; i += 2) order.push_back(i);
    std::mt19937_64 rng(123456);
    std::shuffle(order.begin(), order.end(), rng);

    // warm-up
    engine.run(world, 5);

    auto start = std::chrono::high_resolution_clock::now();
    for (int t = 0; t < ticks; ++t) {
        movement_system_random(world.registry, world.registry.get_components<Transform>(), world.registry.get_components<Velocity>(), order);
    }
    auto end = std::chrono::high_resolution_clock::now();

    double total = std::chrono::duration<double>(end - start).count();
    double per_tick = total / ticks;

    int components = 6;
    int systems = 1;

    std::cout << bench_name << "," << entity_count << "," << components << "," << systems << "," << ticks << "," << total << "," << per_tick << "\n";

    return 0;
}
