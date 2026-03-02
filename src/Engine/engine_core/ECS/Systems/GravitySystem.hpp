#pragma once

#include "../Components/Transform.hpp"
#include "../Components/Motion.hpp"
#include "../World.hpp"

void GravitySystem(ecs::World &w, const float dt, ecs::sparse_array<Transform>& trns, ecs::sparse_array<Motion>& mots);
