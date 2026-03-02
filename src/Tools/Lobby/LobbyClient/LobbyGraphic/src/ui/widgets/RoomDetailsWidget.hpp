/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** RoomDetailsWidget
*/

#pragma once

#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>

#include "ChatWidget.hpp"

class LobbyController;

class RoomDetailsWidget : public QFrame {
    Q_OBJECT

    public:
        explicit RoomDetailsWidget(LobbyController *ctrl, QWidget *parent = nullptr);
        void setRoomInfo(const QString &roomName, const QStringList &players, const QString &currentPseudo);

        void setLocalPlayerReady(bool ready);

    signals:
        void backClicked();
        void readyClicked();
        void kickPlayerRequested(const QString &pseudo);

    protected:
        void resizeEvent(QResizeEvent *event) override;

    private:

        LobbyController *_controller;
        ChatWidget *_chatWidget;
        QPushButton *_toggleChatBtn;
        QLabel *_notificationBadge;
        bool _chatVisible;

        QLabel *roomNameLabel;
        QListWidget *playerList;
        QPushButton *readyButton;
        QPushButton *backButton;

        bool isReady;
        void updateReadyButtonState();
        void updateBadgePosition();
        void updateChatPosition();
};
