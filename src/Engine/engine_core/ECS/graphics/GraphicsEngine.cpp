#include "./GraphicsEngine.hpp"
#include "../World.hpp"

namespace ecs {

void GraphicRegisterSystem::operator()(
	World &w, const float dt,
	sparse_array<Transform>& trans,
	sparse_array<Renderable>& trend,
	sparse_array<Texture>& ttxtu,
	sparse_array<Text>& texts) const {

    // SFMLGraphicsEngine &_gfx = w.ctx().get<SFMLGraphicsEngine>();
    // Ideally, cache this vector as a member of the class to avoid reallocating memory every frame
    // static std::vector<ecs::entity> toDraw; 
    // toDraw.clear(); 
    // However, for thread safety in future, keep it local or per-instance.
    std::vector<ecs::entity> toDraw;
    toDraw.reserve(trend.size()); // Reserve to prevent reallocations

    // Optimization: Iterate the smallest array. 
    // Usually Renderable is smaller than Transform.
    // However, your sparse_array doesn't support "iterate active only" yet.
    // We stick to index loop for now but check validity fast.
    
    for (size_t i = 0; i < trend.size(); ++i) {
        // Direct access checks
        if (trend[i] && trend[i]->toDraw && trans[i] && (ttxtu[i] || texts[i])) {
            toDraw.push_back(w.registry.entity_from_index(i));
        }
    }

    // Sort
    std::sort(toDraw.begin(), toDraw.end(),
        [&](ecs::entity a, ecs::entity b) {
        	if (ttxtu[a.id()] && ttxtu[b.id()])
            	return ttxtu[a.id()]->z_index < ttxtu[b.id()]->z_index;
            if (texts[a.id()] && ttxtu[b.id()])
            	return texts[a.id()]->z_index < ttxtu[b.id()]->z_index;
            if (ttxtu[a.id()] && texts[b.id()])
            	return ttxtu[a.id()]->z_index < texts[b.id()]->z_index;
            if (texts[a.id()] && texts[b.id()])
            	return texts[a.id()]->z_index < texts[b.id()]->z_index;
            return false;
        }
    );

    for (auto e : toDraw) {
        auto& tr = *trans[e.id()];

        if (ttxtu[e.id()]) {
	        auto& tx = *ttxtu[e.id()];


	        // LAZY LOADING: If pointer is null, load it now (once)
	        if (tx.texture_ptr == nullptr) {
	            tx.texture_ptr = w.gfx().loadTexture(tx.texture_id, tx.texture_path);
	        }

	        const int rw = tx.rect.size.x;
			const int rh = tx.rect.size.y;
			const int aw = std::abs(rw);
			const int ah = std::abs(rh);

			if (aw > 0 && ah > 0) {
	            // Utiliser tailles absolues pour le centrage, garder le rect d'origine pour le flip
	            w.gfx().drawSprite(tx.texture_ptr, tx.rect, tr.x, tr.y, tr.rotation, tr.scale, tx.spriteColor);
	        } else {
	            auto size = tx.texture_ptr->getSize();
	            w.gfx().drawSprite(tx.texture_ptr, tr.x, tr.y, tr.rotation, tr.scale, tx.spriteColor);
	        }
	    }

	    if (texts[e.id()]) {
        	auto& txt = *texts[e.id()];

        	if (txt.fontPtr == nullptr) {
	            txt.fontPtr = w.gfx().loadFont(txt.fontID, txt.fontPath);
	        }

	        w.gfx().drawText(txt.fontPtr, tr.x + txt.x, tr.y + txt.y, tr.rotation, txt.text, txt.characterSize, txt.fillColor);
        }
    }
}

void SFMLGraphicsEngine::renderAllDrawables(World &w, const float dt) {
	_renderSystem(
		w, dt,
		w.registry.get_components<Transform>(),
		w.registry.get_components<Renderable>(),
		w.registry.get_components<Texture>(),
		w.registry.get_components<Text>()
	);

    if (w.ctx().has<RenderOverlayHook>()) {
        auto& hook = w.ctx().get<RenderOverlayHook>();
        if (hook.draw) {
            hook.draw(w, dt);
        }
    }
}

} // namespace ecs
