/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** BackgroundWidget
*/

#include "BackgroundWidget.hpp"
#include "../../utils/ConfigLoader.hpp"

#include <QPainter>
#include <QtMath>
#include <QDebug>

BackgroundWidget::BackgroundWidget(QWidget *parent)
    : QWidget(parent)
    , offset(0.0f)
    , backgroundColor(10, 10, 12)
    , tileScale(0.27)
    , tileOpacity(0.4)
    , spacing(90)
    , diagonalSpacing(151)
    , angle(45.0)
    , speed(30.0)
    , fps(60)
{
    loadConfig();
    
    QPixmap originalTile(":/clochette.png");
    
    if (originalTile.isNull()) {
        qWarning("[ERREUR] : Impossible de charger :/clochette.png");
        tile = QPixmap(64, 64);
        tile.fill(Qt::magenta); 
    } else {
        int newWidth = originalTile.width() * tileScale;
        int newHeight = originalTile.height() * tileScale;
        QPixmap scaledTile = originalTile.scaled(newWidth, newHeight, 
                                                  Qt::KeepAspectRatio, 
                                                  Qt::SmoothTransformation);

        tile = QPixmap(scaledTile.size());
        tile.fill(Qt::transparent);
        
        QPainter painter(&tile);
        painter.setOpacity(tileOpacity);
        painter.drawPixmap(0, 0, scaledTile);
        painter.end();
    }

    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);

    connect(&timer, &QTimer::timeout, [this]() {
        offset += speed / fps;
        if (offset > spacing) offset -= spacing;
        update();
    });
    
    if (fps > 0) {
        timer.start(1000 / fps);
    }
}

void BackgroundWidget::loadConfig() {
    auto config = ConfigLoader::loadBackgroundConfig();
    
    backgroundColor = config.backgroundColor;
    tileScale = config.tileScale;
    tileOpacity = config.tileOpacity;
    spacing = config.spacing;
    diagonalSpacing = config.diagonalSpacing;
    angle = config.angle;
    speed = config.speed;
    fps = config.fps;
}

void BackgroundWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), backgroundColor);
    
    if (tile.isNull()) return;
    
    float rad = qDegreesToRadians(angle);
    float dx = qCos(rad);
    float dy = -qSin(rad);
    
    int w = width();
    int h = height();
    int diagCount = w / diagonalSpacing + 5;

    for (int d = -5; d < diagCount; d++) {
        float baseX = d * diagonalSpacing;
        bool goingDown = (d % 2 == 0);
        float currentOffset = goingDown ? offset : -offset;
        
        for (int i = -20; i < 50; i++) {
            float x = baseX + i * spacing * dx - currentOffset * dx;
            float y = (h * 0.5) + i * spacing * dy - currentOffset * dy;

            if (x > -100 && x < w + 100 && y > -100 && y < h + 100) {
                p.drawPixmap(x, y, tile);
            }
        }
    }
}
