/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** RoomDetailsWidget - Version avec support daltonisme
*/

#include "RoomDetailsWidget.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStyle>

#include "../../utils/StyleHelper.hpp"
#include "../../controllers/LobbyController.hpp"


RoomDetailsWidget::RoomDetailsWidget(LobbyController *ctrl, QWidget *parent)
    : QFrame(parent)
    , _controller(ctrl)
    , _chatVisible(false)
    , roomNameLabel(nullptr)
    , playerList(nullptr)
    , readyButton(nullptr)
    , backButton(nullptr)
    , isReady(false)
    , _notificationBadge(nullptr)
{
    setStyleSheet("RoomDetailsWidget { background: transparent; border: none; }");
    
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
    
    // Titre de la room
    roomNameLabel = new QLabel("Room Name", this);
    roomNameLabel->setStyleSheet("font-size: 36px; font-weight: bold;"); 
    roomNameLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(roomNameLabel);
    
    // Label
    QLabel *playersLabel = new QLabel("Joueurs dans la room:", this);
    playersLabel->setStyleSheet("font-size: 20px; font-weight: bold;");
    mainLayout->addWidget(playersLabel);
    
    // Liste des joueurs
    playerList = new QListWidget(this);
    mainLayout->addWidget(playerList, 1);
    
    // Boutons Layout
    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(15);
    
    // --- BOUTON RETOUR ---
    backButton = new QPushButton("← Quitter", this);
    backButton->setObjectName("CancelBtn");
    
    connect(backButton, &QPushButton::clicked, this, &RoomDetailsWidget::backClicked);
    
    // --- BOUTON READY ---
    readyButton = new QPushButton("READY", this);
    readyButton->setObjectName("ReadyBtn"); // Nouvel ObjectName pour le ciblage CSS
    updateReadyButtonState(); 

    connect(readyButton, &QPushButton::clicked, this, [this]() {
        readyButton->setEnabled(false);
        readyButton->setText("..."); 
        emit readyClicked();
    });
    
    buttonLayout->addWidget(backButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(readyButton);

    _toggleChatBtn = new QPushButton("Chat", this);
    _toggleChatBtn->setObjectName("ChatToggleBtn");
    _toggleChatBtn->setFixedSize(120, 50);
    _toggleChatBtn->setCursor(Qt::PointingHandCursor);

    buttonLayout->insertWidget(1, _toggleChatBtn);

    _notificationBadge = new QLabel(this);
    _notificationBadge->setFixedSize(12, 12);

    _notificationBadge->setStyleSheet(
        "background-color: #FF0000;"
        "border-radius: 6px;"
        "border: 1px solid #FFFFFF;"
    );
    _notificationBadge->hide();

    // --- CREATION DU WIDGET CHAT ---
    _chatWidget = new ChatWidget(this);
    _chatWidget->setObjectName("LobbyChatWidget");
    _chatWidget->hide();
    _chatWidget->move(50, 50);


    // --- LOGIQUE TOGGLE ---
    connect(_toggleChatBtn, &QPushButton::clicked, this, [this]() {
        _chatVisible = !_chatVisible;
        
        if (_chatVisible) {
            _chatWidget->show();
            _chatWidget->raise();

            QPoint listPos = playerList->pos();
            QPoint btnPos = _toggleChatBtn->pos();

            _chatWidget->move(listPos.x(), btnPos.y() - _chatWidget->height() - 20);

            _notificationBadge->hide();
        } else {
            _chatWidget->hide();
        }
    });

    // --- LOGIQUE RESEAU ---
    if (_controller) {
        connect(_chatWidget, &ChatWidget::messageSent, _controller, &LobbyController::sendChatMessage);

        connect(_controller, &LobbyController::chatMessageReceived, this, [this](const QString &sender, const QString &msg) {

            _chatWidget->addMessage(sender, msg);

            if (!_chatVisible) {
                _notificationBadge->show();
                _notificationBadge->raise();
                updateBadgePosition();
            }
        });
    }
    
    mainLayout->addLayout(buttonLayout);
}

void RoomDetailsWidget::resizeEvent(QResizeEvent *event) {
    QFrame::resizeEvent(event);
    updateBadgePosition();
    updateChatPosition();
}

void RoomDetailsWidget::updateChatPosition() {
    if (_chatWidget && _chatVisible) {
        QPoint listPos = playerList->pos();
        QPoint btnPos = _toggleChatBtn->pos();

        _chatWidget->move(listPos.x(), btnPos.y() - _chatWidget->height() - 20);
    }
}

void RoomDetailsWidget::updateBadgePosition() {
    if (_toggleChatBtn && _notificationBadge && _notificationBadge->isVisible()) {
        QPoint btnPos = _toggleChatBtn->pos();

        int x = btnPos.x() + _toggleChatBtn->width() - _notificationBadge->width() + 3;
        int y = btnPos.y() - 3;
        
        _notificationBadge->move(x, y);
    }
}

void RoomDetailsWidget::setRoomInfo(const QString &roomName, const QStringList &players, const QString &currentPseudo) {
    QString lastRoomName = roomNameLabel->text();
    roomNameLabel->setText(roomName);

    if (lastRoomName != roomName) {
        _chatWidget->clearMessageHistory();
        _chatWidget->hide();
    }

    playerList->clear();

    // Récupérer les infos complètes depuis le controller
    if (!_controller) return;
    
    RoomInfo roomInfo = _controller->getCurrentRoomInfo();  // <-- CHANGEMENT ICI
    QString cleanCurrentPseudo = currentPseudo.trimmed();
    
    // Vérifier si le joueur local est l'owner
    bool isLocalPlayerOwner = false;
    for (const auto &p : roomInfo.players) {
        if (QString::fromStdString(p.pseudo).trimmed() == cleanCurrentPseudo && p.isOwner) {
            isLocalPlayerOwner = true;
            break;
        }
    }

    // Construire la liste avec les infos complètes
    for (const auto &playerInfo : roomInfo.players) {
        QString playerName = QString::fromStdString(playerInfo.pseudo);
        bool isReady = playerInfo.isReady;
        bool isOwner = playerInfo.isOwner;
        
        QListWidgetItem *item = new QListWidgetItem(playerList);
        
        // --- 1. Conteneur Transparent ---
        QWidget *itemWidget = new QWidget();
        itemWidget->setObjectName("PlayerItemWidget");
        itemWidget->setAttribute(Qt::WA_TranslucentBackground);

        // --- 2. Layout ---
        QHBoxLayout *layout = new QHBoxLayout(itemWidget);
        layout->setContentsMargins(10, 5, 10, 5);
        layout->setSpacing(10);

        // --- 3. Couronne si owner ---
        if (isOwner) {
            QLabel *crownLabel = new QLabel("👑");
            crownLabel->setStyleSheet("font-size: 20px; background: transparent; border: none;");
            crownLabel->setFixedWidth(30);
            layout->addWidget(crownLabel);
        }

        // --- 4. Label (Texte) avec statut ready ---
        QString displayText = playerName;
        if (isReady) {
            displayText += " ✓";  // Coche pour ready
        }
        
        QLabel *nameLabel = new QLabel(displayText);
        nameLabel->setStyleSheet(
            "color: white; "
            "font-family: 'Arial'; "
            "font-size: 18px; "
            "font-weight: bold; "
            "background: transparent; "
            "border: none;"
        );
        nameLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        nameLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        
        layout->addWidget(nameLabel);
        layout->addStretch();

        // --- 5. Bouton Kick (seulement si je suis owner ET ce n'est pas moi) ---
        QString cleanPlayerName = playerName.trimmed();
        
        if (isLocalPlayerOwner && cleanPlayerName != cleanCurrentPseudo) {
            QPushButton *kickBtn = new QPushButton("KICK");
            kickBtn->setObjectName("KickBtn");
            kickBtn->setCursor(Qt::PointingHandCursor);
            kickBtn->setFixedSize(60, 30);
            kickBtn->setMinimumSize(60, 30);
            kickBtn->show();
            kickBtn->raise();
            
            connect(kickBtn, &QPushButton::clicked, this, [this, cleanPlayerName]() {
                emit kickPlayerRequested(cleanPlayerName);
            });
            layout->addWidget(kickBtn);
        }

        itemWidget->setLayout(layout);

        int itemHeight = 50;
        item->setSizeHint(QSize(itemWidget->sizeHint().width(), itemHeight));
        
        playerList->setItemWidget(item, itemWidget);
    }
}

void RoomDetailsWidget::setLocalPlayerReady(bool ready) {
    if (isReady != ready) {
        isReady = ready;
        updateReadyButtonState();
    }
}

void RoomDetailsWidget::updateReadyButtonState() {
    readyButton->setEnabled(true);
    
    // Utilisation de propriétés dynamiques pour gérer l'état via CSS
    if (isReady) {
        readyButton->setText("NOT READY");
        readyButton->setProperty("readyState", "notReady");
    } else {
        readyButton->setText("READY");
        readyButton->setProperty("readyState", "ready");
    }
    
    // Force la mise à jour du style
    readyButton->style()->unpolish(readyButton);
    readyButton->style()->polish(readyButton);
}
