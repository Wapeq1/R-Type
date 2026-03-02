/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Enemy
*/

#pragma once
#include <string>

enum EnemyType {
    Dummy,
    Shooter,
    VPattern,
    Tracker,
    Boss1
};

// Component representing an enemy entity
// baseY: the central Y position around which the enemy moves
// YVariation: the maximum distance above and below baseY the enemy can move
// dir: direction of vertical movement (1 for down, -1 for up)
struct Enemy {
    EnemyType type;
    int YVariation = 200;
    int baseY = 500;
    int dir = 1;
};
