#pragma once

#include "../Components/Camera.hpp"
#include "../World.hpp"


void CameraUpdateSystem(ecs::World &w, const float dt, ecs::sparse_array<Camera>& cams);
