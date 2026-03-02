/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** PlayerInputsSystem
*/

#include "PlayerInputsSystem.hpp"
#include "SendGameStateSystem.hpp"

void PlayerMovement(ecs::World &w, size_t i, PlayerStat& p, Motion& m, Transform& t)
{
    float repulsionForce = 5000.0f;
    float movementForce = 700.f / (1 + p.laserOn * 4);
    float maxX = 960.f;
    float maxY = 540.f;
    float minX = -960.f;
    float minY = -540.f;

    if (t.x > maxX)
        m.forceX += -repulsionForce;
    if (t.x < minX)
        m.forceX += repulsionForce;
    if (t.y > maxY)
        m.forceY += -repulsionForce;
    if (t.y < minY)
        m.forceY += repulsionForce;

    if (t.x > minX && w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Left))
        m.forceX += -movementForce;
    if (t.y > minY && w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Up))
        m.forceY += -movementForce;
    if (t.x < maxX && w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Right))
        m.forceX += movementForce;
    if (t.y < maxY && w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Down))
        m.forceY += movementForce;
}

void PlayerInvincibleMode(ecs::World &w, size_t i, PlayerStat& p,
    ecs::sparse_array<BoxCollider>& colliders)
{
    auto& healths = w.registry.get_components<Health>();
    if (w.npt().wasReleased(p.ownedBy, ecs::KeyCode::Key_I)) {
        BoxCollider& collider = *colliders[i];
        if (collider._unaffectedLayers.find(TAG_ENEMY) == collider._unaffectedLayers.end()
            && collider._unaffectedLayers.find(TAG_ENEMY_BULLET) == collider._unaffectedLayers.end()) {
            collider._unaffectedLayers.insert(TAG_ENEMY);
            collider._unaffectedLayers.insert(TAG_ENEMY_BULLET);
            collider._unaffectedLayers.insert(TAG_METEOR);
            healths[i]->invincible = false;
            std::cout << "[PlayerInputsSystem] Invincibility OFF for player " << p.pseudo << std::endl;
        } else {
            collider._unaffectedLayers.erase(TAG_ENEMY);
            collider._unaffectedLayers.erase(TAG_ENEMY_BULLET);
            collider._unaffectedLayers.erase(TAG_METEOR);
            healths[i]->invincible = true;
            std::cout << "[PlayerInputsSystem] Invincibility ON for player " << p.pseudo << std::endl;
        }
    }
}

void CheckPlayerAlive(ecs::World &w, PlayerStat& p, Health &health) {
    p.alive = health.alive;
}

void SkipPhase(ecs::World &w, PlayerStat& p)
{
    if (!w.npt().wasReleased(p.ownedBy, ecs::KeyCode::Key_O))
        return;
    auto& bossSpawnState = w.ctx().get<BossSpawnState>();
    bossSpawnState.phase += 1;
}

void ChangePlayerSkin(ecs::World &w, const float dt, PlayerStat &p, NetRendererID &netrender, rtype::GameState &gs)
{
    
    gs.changeSkinTimer += dt;
    
    if (gs.changeSkinTimer < gs.changeSkinDelay)
        return;
    
    if (w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_Right) || w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Right)) {
        if (netrender.id == static_cast<uint16_t>(ecs::VisualAssetID::Player5)) {
            netrender.id = static_cast<uint16_t>(ecs::VisualAssetID::Player1);
        } else {
            ++netrender.id;
        }
        gs.changeSkinTimer = 0.f;
    } else if (w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_Left) || w.npt().isHeld(p.ownedBy, ecs::KeyCode::Key_Left)) {
        if (netrender.id == static_cast<uint16_t>(ecs::VisualAssetID::Player1)) {
            netrender.id = static_cast<uint16_t>(ecs::VisualAssetID::Player5);
        } else {
            --netrender.id;
        }
        gs.changeSkinTimer = 0.f;
    }
}

void ChangeFriendlyFire(ecs::World &w, const float dt, PlayerStat &p, ecs::sparse_array<BoxCollider>& colliders)
{
    if (!w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_F))
        return;

    for (size_t i = 0; i < colliders.size(); ++i) {
        if (!colliders[i])
            continue;
        BoxCollider& collider = *colliders[i];
        if (collider._unaffectedLayers.find(TAG_PLAYER_BULLET) == collider._unaffectedLayers.end()) {
            collider._unaffectedLayers.insert(TAG_PLAYER_BULLET);
            std::cout << "[PlayerInputsSystem] Friendly Fire ON for player " << p.pseudo << std::endl;
        } else {
            collider._unaffectedLayers.erase(TAG_PLAYER_BULLET);
            std::cout << "[PlayerInputsSystem] Friendly Fire OFF for player " << p.pseudo << std::endl;
        }
    }
}

void ChangePlayerWeapon(ecs::World &w, const float dt, PlayerStat &p, Weapon &weap)
{
    if (w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_Up) || w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_Down)) {
        if (weap.type == WeaponType::Basic) {
            weap.type = WeaponType::Laser;
            p.laserOn = false;
        } else if (weap.type == WeaponType::Laser) {
            weap.type = WeaponType::Basic;
            p.laserOn = false;
        }
    }
}

void CheckPlayerReady(ecs::World &w, PlayerStat &p, rtype::GameState &gs)
{
    if (w.npt().wasPressed(p.ownedBy, ecs::KeyCode::Key_R)) {
        p.playerReady = true;
        ++gs.playersReady;
        if (gs.playersReady >= gs.playerCount) {
            gs.inMenu = false;
            gs.inMenutoGame = true;
            gs.inGame = false;
            SendStateSystem(w);
        }
    }
}

void PlayerInputsSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<NetRendererID>& netrenders,
    ecs::sparse_array<Weapon>& weapons,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<BoxCollider>& colliders)
{
    auto &gs = w.ctx().get<rtype::GameState>();

    for (size_t i = 0; i < tarr.size(); ++i) {
        if (!plys[i] || !mots[i] || !tarr[i])
            continue;

        Motion& m = *mots[i];
        Transform& t = *tarr[i];

        if (gs.inMenu){
            ChangePlayerSkin(w, dt, *plys[i], *netrenders[i], gs);
            ChangePlayerWeapon(w, dt, *plys[i], *weapons[i]);
            ChangeFriendlyFire(w, dt, *plys[i], colliders);
            if (!plys[i]->playerReady) {
                CheckPlayerReady(w, *plys[i], gs);
            }
        }

        if (gs.inGame || gs.inMenutoGame) {
            if (plys[i]->alive) {
                CheckPlayerAlive(w, *plys[i], *healths[i]);
                PlayerMovement(w, i, *plys[i], m, t);
            }
            PlayerInvincibleMode(w, i, *plys[i], colliders);
            SkipPhase(w, *plys[i]);
        }
    }
}