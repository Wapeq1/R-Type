/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Health
*/

#pragma once

struct Health {
    bool invincible = false;
    bool alive = true;
    int current = 100;
    int max = 100;

    bool hit = false;
    float hitDuration = 0.f;
    float hitMaxDuration = 0.2f;
};
