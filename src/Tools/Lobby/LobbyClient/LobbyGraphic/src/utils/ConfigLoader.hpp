/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ConfigLoader
*/

#pragma once

#include <QColor>

struct BackgroundConfig {
    QColor backgroundColor;
    double tileScale;
    double tileOpacity;
    int spacing;
    int diagonalSpacing;
    double angle;
    double speed;
    int fps;
};

struct MenuConfig {
    double marginPercent;
    double heightPercent;
    int borderRadius;
    QColor backgroundColor;
    int borderWidth;
    QColor borderColor;
};

class ConfigLoader {
    public:
        static BackgroundConfig loadBackgroundConfig();
        static MenuConfig loadMenuConfig();
        
    private:
        ConfigLoader() = default;
};
