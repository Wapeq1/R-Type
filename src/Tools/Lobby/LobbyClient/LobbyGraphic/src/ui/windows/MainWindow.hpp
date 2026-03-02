/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MainWindow
*/

#pragma once

#include <QWidget>
#include <QResizeEvent>
#include <QPushButton> 
#include "../../models/LobbyStructs.hpp"
#include "../widgets/SettingsWidget.hpp"

// Forward declarations
class BackgroundWidget;
class MenuWidget;
class LobbyController;
class NameInputWidget;
class LoadingOverlay;

class MainWindow : public QWidget {
    Q_OBJECT

    public:
        explicit MainWindow(LobbyController *controller, QWidget *parent = nullptr);

    protected:
        void closeEvent(QCloseEvent *ev) override;
        void resizeEvent(QResizeEvent *event) override;

    private slots:
        void onNameEntered(const QString &name);

        void onPresenceConfirmed();

        void onRoomJoined(const QString &roomName);
        void onRoomInfoUpdated(const RoomInfo &info);
        void onGameStarted(int port);
        
    private:
        BackgroundWidget *background;
        MenuWidget *menu;
        NameInputWidget *nameInput;
        LoadingOverlay *loader;
        LobbyController *controller;

        QPushButton *settingsBtn;
        SettingsWidget *settingsWidget;

        bool isSettingsOpen = false;
};
