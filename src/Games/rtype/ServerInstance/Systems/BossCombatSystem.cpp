/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** BossCombatSystem
*/

#include "BossCombatSystem.hpp"
#include <cmath>
#include <limits>
#include "../../shared/VisualAssetID.hpp"

namespace {

// (gardé si tu en as encore besoin ailleurs; sinon tu peux le supprimer)
[[maybe_unused]] int findNearestPlayerIndexByY(const Transform& bossT,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<PlayerStat>& plys)
{
    float bestDistance = std::numeric_limits<float>::infinity();
    int bestIndex = -1;

    for (size_t j = 0; j < plys.size(); ++j) {
        if (!plys[j] || !tarr[j]) {
            continue;
        }

        const float dY = std::abs(tarr[j]->y - bossT.y);
        if (dY < bestDistance) {
            bestDistance = dY;
            bestIndex = static_cast<int>(j);
        }
    }

    return bestIndex;
}

static void applyIdleYBobbing(Boss& boss, Transform& t, Motion& m)
{
    // Idle
}

static void updateCastorBoss(ecs::World& w,
    size_t i,
    Boss& boss,
    Transform& t,
    Motion& m,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<NetRendererID>& renderIds,
    ecs::sparse_array<BoxCollider>& colliders)
{
    // Transition phase 2 Castor
    if (healths[i] && healths[i]->current <= healths[i]->max * 0.5f && boss.phase < 2) {
        boss.phase = 2;

        auto& weapons = w.registry.get_components<Weapon>();
        if (i < weapons.size() && weapons[i]) {
            weapons[i]->fireRate *= 0.5f; // tire plus vite en phase 2
        }

        if (renderIds[i]) {
            renderIds[i]->id = static_cast<uint16_t>(ecs::VisualAssetID::CastorPhase2);
        }

        if (colliders[i]) {
            BoxCollider& collider = *colliders[i];
            const float newWidth = collider.width * 0.3f;
            const float newHeight = collider.height * 0.3f;
            collider.width = newWidth;
            collider.height = newHeight;
            collider.positionX = (-newWidth * 0.5f + 100.f);
            collider.positionY = -newHeight * 0.5f;
        }
    }

    applyIdleYBobbing(boss, t, m);
}

static void updateMorgotBoss(ecs::World& /*w*/,
    size_t /*i*/,
    Boss& boss,
    Transform& t,
    Motion& m,
    ecs::sparse_array<Health>& /*healths*/,
    ecs::sparse_array<NetRendererID>& /*renderIds*/,
    ecs::sparse_array<BoxCollider>& /*colliders*/)
{
    // Pour Morgot: pas de logique de phase 2 ici (si tu veux, ajoute-la)
    applyIdleYBobbing(boss, t, m);
}

} // namespace

void BossCombatSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Boss>& bosses,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<NetRendererID>& renderIds,
    ecs::sparse_array<BoxCollider>& colliders)
{
    auto &gs = w.ctx().get<rtype::GameState>();
    
    if (!gs.inGame)
        return;

    (void)dt;
    (void)plys;

    for (size_t i = 0; i < bosses.size(); ++i) {
        if (!bosses[i] || !tarr[i] || !mots[i]) {
            continue;
        }

        Boss& boss = *bosses[i];
        Transform& t = *tarr[i];
        Motion& m = *mots[i];

        if (!boss.initialized) {
            boss.baseY = t.y; // "milieu" = y initial
            boss.initialized = true;
        }

        if (boss.hp <= 0) {
            w.registry.kill_entity(w.registry.entity_from_index(i));
            continue;
        }

        // Phase 0: boss enters the arena.
        if (boss.phase == 0) {
            if (t.x > boss.targetX) {
                m.forceX = -boss.entrySpeed; // entrée rapide
            } else {
                boss.phase = 1;
                m.forceX = 0.0f;
                m.velocityX = 0.0f;
                boss.baseY = t.y; // baseY fixé une fois arrivé
            }
            continue;
        }

        if (boss.name == "Castor") {
            updateCastorBoss(w, i, boss, t, m, healths, renderIds, colliders);
        } else if (boss.name == "Morgot") {
            updateMorgotBoss(w, i, boss, t, m, healths, renderIds, colliders);
        } else {
            // fallback: comportement "Morgot"
            updateMorgotBoss(w, i, boss, t, m, healths, renderIds, colliders);
        }
    }
}
