// Shared/Components.hpp
#pragma once

#include <cstddef>

struct Force {
    int attachedTo = -1;
    int kOffSetX = 0;
    int kOffSetY = 0;
};

struct Rotator {
    int rotationSpeed = 2;
};
