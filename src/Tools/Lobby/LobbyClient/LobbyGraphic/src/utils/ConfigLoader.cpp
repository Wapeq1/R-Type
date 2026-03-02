#include "ConfigLoader.hpp"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

#include <iostream>

BackgroundConfig ConfigLoader::loadBackgroundConfig() {
    BackgroundConfig config;
    
    // Valeurs par défaut
    config.backgroundColor = QColor(10, 10, 12);
    config.tileScale = 0.27;
    config.tileOpacity = 0.4;
    config.spacing = 90;
    config.diagonalSpacing = 151;
    config.angle = 45.0;
    config.speed = 30.0;
    config.fps = 60;
    
    QFile configFile("lobby_config.json");

    if (!configFile.open(QIODevice::ReadOnly)) {
        QFileInfo info(configFile);
        qWarning() << "[ConfigLoader] Cannot open lobby_config.json, using defaults settings for Background";
        return config;
    }

    QJsonDocument doc = QJsonDocument::fromJson(configFile.readAll());
    configFile.close();

    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "[ConfigLoader] Invalid JSON in config.json";
        return config;
    }

    QJsonObject bg = doc.object()["background"].toObject();
    QJsonObject tileObj = bg["tile"].toObject();
    QJsonObject animObj = bg["animation"].toObject();
    QJsonObject colorObj = bg["colors"].toObject()["background"].toObject();

    config.tileScale = tileObj["scale"].toDouble(config.tileScale);
    config.tileOpacity = tileObj["opacity"].toDouble(config.tileOpacity);
    config.spacing = tileObj["spacing"].toInt(config.spacing);
    config.diagonalSpacing = tileObj["diagonalSpacing"].toInt(config.diagonalSpacing);
    config.angle = animObj["angle"].toDouble(config.angle);
    config.speed = animObj["speed"].toDouble(config.speed);
    config.fps = animObj["fps"].toInt(config.fps);
    config.backgroundColor = QColor(
        colorObj["r"].toInt(10),
        colorObj["g"].toInt(10),
        colorObj["b"].toInt(12)
    );
    
    return config;
}

MenuConfig ConfigLoader::loadMenuConfig() {
    MenuConfig config;
    
    // Valeurs par défaut
    config.marginPercent = 0.08;
    config.heightPercent = 0.80;
    config.borderRadius = 20;
    config.backgroundColor = QColor(30, 30, 35, 230);
    config.borderWidth = 2;
    config.borderColor = QColor(60, 60, 70);
    
    QFile configFile("lobby_config.json");

    if (!configFile.open(QIODevice::ReadOnly)) {
        QFileInfo info(configFile);
        qWarning() << "[ConfigLoader] Cannot open lobby_config.json, using defaults settings for Menu";
        return config;
    }

    QJsonDocument doc = QJsonDocument::fromJson(configFile.readAll());
    configFile.close();

    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "[ConfigLoader] Invalid JSON in config.json";
        return config;
    }

    QJsonObject menuObj = doc.object()["menu"].toObject();
    QJsonObject colorsObj = menuObj["colors"].toObject();
    QJsonObject bgObj = colorsObj["background"].toObject();
    QJsonObject borderObj = colorsObj["border"].toObject();

    config.marginPercent = menuObj["marginPercent"].toDouble(config.marginPercent);
    config.heightPercent = menuObj["heightPercent"].toDouble(config.heightPercent);
    config.borderRadius = menuObj["borderRadius"].toInt(config.borderRadius);
    config.borderWidth = menuObj["borderWidth"].toInt(config.borderWidth);
    config.backgroundColor = QColor(
        bgObj["r"].toInt(30),
        bgObj["g"].toInt(30),
        bgObj["b"].toInt(35),
        bgObj["a"].toInt(230)
    );
    config.borderColor = QColor(
        borderObj["r"].toInt(60),
        borderObj["g"].toInt(60),
        borderObj["b"].toInt(70)
    );
    
    return config;
}
