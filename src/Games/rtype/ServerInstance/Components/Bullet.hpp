/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Bullet
*/

#pragma once

enum BulletType {
    Basic,
    Tracking,
    Spread,
    Laser
};

struct Bullet {
    int speed = 0;
    int lifetime = 5;
    BulletType bulletType = BulletType::Basic;

    size_t shooter = 0;
};
