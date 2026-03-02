/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** RoomWidget
*/

#include "RoomWidget.hpp"

#include <QVBoxLayout>
#include <QMouseEvent>
#include <QEnterEvent>
#include "../../utils/StyleHelper.hpp"

RoomWidget::RoomWidget(const QString &roomName, std::string roomId, int playerCount, int maxPlayers, QWidget *parent)
    : QFrame(parent)
    , name(roomName)
    , id(roomId)
    , players(playerCount)
    , maxPlayers(maxPlayers)
    , nameLabel(nullptr)
    , playerCountLabel(nullptr)
{
    // Important pour que le CSS s'applique sur un QFrame personnalisé
    setAttribute(Qt::WA_StyledBackground, true);

    setFixedHeight(80);
    setCursor(Qt::PointingHandCursor);

    setObjectName("RoomWidget");
    
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 15, 20, 15);
    
    nameLabel = new QLabel(roomName, this);
    // Je garde la taille spécifique ici pour l'instant, mais j'ai retiré les couleurs en dur
    nameLabel->setStyleSheet("font-size: 24px; font-weight: bold; background: transparent; border: none;");
    
    playerCountLabel = new QLabel(QString("%1/%2 joueurs").arg(playerCount).arg(maxPlayers), this);
    // Idem, taille conservée, couleurs déléguées (le CSS global mettra la couleur par défaut ou via classe)
    playerCountLabel->setStyleSheet("color: rgb(180, 180, 190); font-size: 16px; background: transparent; border: none;");
    
    layout->addWidget(nameLabel);
    layout->addWidget(playerCountLabel);
}

void RoomWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        QString roomId = QString::fromStdString(this->id);
        emit roomClicked(roomId);
    }
    QFrame::mousePressEvent(event);
}

void RoomWidget::enterEvent(QEnterEvent *event) {
    QFrame::enterEvent(event);
}

void RoomWidget::leaveEvent(QEvent *event) {
    QFrame::leaveEvent(event);
}