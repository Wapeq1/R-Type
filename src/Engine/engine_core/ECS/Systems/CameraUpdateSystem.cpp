#include "CameraUpdateSystem.hpp"

void CameraUpdateSystem(ecs::World &w, const float dt, ecs::sparse_array<Camera>& cams) {
	// SFMLGraphicsEngine &gfx = w.ctx().get<SFMLGraphicsEngine>();

	for (size_t i = 0; i < cams.size(); ++i) {
		if (cams[i]) {
			w.gfx().updateWindowFromCamera(*cams[i]);
		}
    }
}
