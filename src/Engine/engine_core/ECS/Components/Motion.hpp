#pragma once

struct Motion {
    float velocityX = 0.0f;
    float velocityY = 0.0f;

    float forceX = 0.0f;
    float forceY = 0.0f;

    float maxSpeed = 0.0f;

    // set to 0 if no slow down wanted
    float mass = 1.0f;
};
