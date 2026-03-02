#include "GravitySystem.hpp"
#include <math.h>

void GravitySystem(ecs::World &w, const float dt, ecs::sparse_array<Transform> &trns, ecs::sparse_array<Motion> &mots) {
	const WorldConfig cfg = w.config();   // read gravity + air resistance

    for (size_t i = 0; i < mots.size(); ++i) {
        if (!mots[i] || !trns[i])
            continue;

        Motion& m = *mots[i];
        Transform& t = *trns[i];

        // Gravity always adds downward velocity.
        m.velocityY += cfg._gravity * dt;

        m.velocityX += m.forceX * dt;
        m.velocityY += m.forceY * dt;

        // Reset force for next frame
        m.forceX = 0.0f;
        m.forceY = 0.0f;

        // Apply mass-dependent drag
        m.velocityX -= m.velocityX * cfg._airResistance * m.mass * dt;
        m.velocityY -= m.velocityY * cfg._airResistance * m.mass * dt;

        float speed = std::sqrt(m.velocityX*m.velocityX + m.velocityY*m.velocityY);
        if (speed > m.maxSpeed && m.maxSpeed > 0) {
            float factor = m.maxSpeed / speed;
            m.velocityX *= factor;
            m.velocityY *= factor;
        }

        // Integrate position
        t.x += m.velocityX * dt;
        t.y += m.velocityY * dt;
    }
}
