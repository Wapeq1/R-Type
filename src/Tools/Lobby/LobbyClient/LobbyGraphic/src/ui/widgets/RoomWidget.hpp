/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** RoomWidget
*/

#pragma once

#include <QFrame>
#include <QLabel>
#include <QString>

class RoomWidget : public QFrame {
    Q_OBJECT

    public:
        explicit RoomWidget(const QString &roomName, std::string roomId, int playerCount, int maxPlayers, QWidget *parent = nullptr);
        QString getRoomName() const { return name; }
        std::string getRoomId() const { return id; }

    signals:
        void roomClicked(const QString &roomId);
        
    protected:
        void mousePressEvent(QMouseEvent *event) override;
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        
    private:
        QString name;
        std::string id;
        int players;
        int maxPlayers;
        QLabel *nameLabel;
        QLabel *playerCountLabel;
};
