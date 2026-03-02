/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Boss
*/

#pragma once
#include <string>

struct Boss {
    std::string name;
    int phase = 0;
    int hp = 1000;
    float baseY = 0.0f;
    float yVariation = 160.0f;
    int dir = 1;
    float targetX = 800.0f;
    float entrySpeed = 450.0f;
    float moveSpeed = 350.0f;
    float aimLerp = 0.12f;
    bool initialized = false;
};
