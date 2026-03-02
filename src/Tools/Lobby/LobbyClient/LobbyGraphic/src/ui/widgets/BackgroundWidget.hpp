/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** BackgroundWidget
*/

#pragma once

#include <QWidget>
#include <QPaintEvent>
#include <QTimer>
#include <QPixmap>
#include <QColor>

class BackgroundWidget : public QWidget {
    Q_OBJECT

    public:
        explicit BackgroundWidget(QWidget *parent = nullptr);
        
    protected:
        void paintEvent(QPaintEvent *event) override;
        
    private:
        void loadConfig();
        
        QPixmap tile;
        QTimer timer;
        float offset;
        
        // Configuration
        QColor backgroundColor;
        double tileScale;
        double tileOpacity;
        int spacing;
        int diagonalSpacing;
        double angle;
        double speed;
        int fps;
};
