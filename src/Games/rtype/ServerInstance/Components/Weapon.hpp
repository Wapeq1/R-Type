/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Weapon
*/

#pragma once

enum class WeaponType {
    Basic,
    Laser
};

struct Weapon {
    float fireRate = 0.5f;
    float timeSinceLastShot = 0.0f;

    WeaponType type = WeaponType::Basic;

    float loadLaserTime = 0.f;
    float loadLaserTimeNeeded = 2.0f;
    bool laserLoadStarted = false;

    float shootLaserTime = 0.f;
    float shootLaserTimeNeeded = 5.0f;
    bool laserShootStarted = false;
};
