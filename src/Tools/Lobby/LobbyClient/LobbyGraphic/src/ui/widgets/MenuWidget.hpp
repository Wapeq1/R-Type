/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MenuWidget Header
*/

#pragma once

#include <QFrame>
#include <QStackedLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QTimer>
#include <QLabel>
#include <QColor>
#include <vector>
#include "../../models/Room.hpp"
#include "../../models/LobbyStructs.hpp"

// Forward declarations
class RoomCreationWidget;
class RoomDetailsWidget;
class LobbyController;
class SettingsWidget;

class MenuWidget : public QFrame {
    Q_OBJECT

    public:
        explicit MenuWidget(LobbyController *controller, QWidget *parent = nullptr);

        void showRoomList();
        void showRoomDetails(const QString &roomName);

        void updateRoomDetails(const RoomInfo &info);
        void updateRoomList(const std::vector<RoomInfo> &rooms);

        double getMarginPercent() const { return marginPercent; }
        double getHeightPercent() const { return heightPercent; }

    signals:
        void joinRoomRequested(const QString &roomId);

    private slots:
        void onRoomClicked(const QString &roomId);
        void onBackToLobby();
        void onReadyClicked();

        void onRefreshClicked();
        void onRefreshTimeout();

        void onCreateRoomClicked();
        void onCancelCreation();
        void onSubmitCreation(const QString &name, int max, int gameId);

    private:
        void loadConfig();
        void setupRoomList();
        void setupRoomDetails();

        void setupRoomCreation();

        LobbyController *controller;
        QStackedLayout *stackedLayout;

        QWidget *roomListWidget;
        QScrollArea *scrollArea;
        QVBoxLayout *roomsLayout;

        // Room list
        QPushButton *refreshButton;
        QTimer *refreshCooldownTimer;

        // Room create
        QPushButton *createRoomButton;
        RoomCreationWidget *roomCreationWidget;

        RoomDetailsWidget *roomDetailsWidget;

        // Configuration
        double marginPercent;
        double heightPercent;
        int borderRadius;
        QColor backgroundColor;
        int borderWidth;
        QColor borderColor;
};
