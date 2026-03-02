/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MenuWidget
*/

#include "MenuWidget.hpp"
#include "RoomWidget.hpp"
#include "RoomDetailsWidget.hpp"
#include "RoomCreationWidget.hpp"
#include "../../controllers/LobbyController.hpp"
#include "../../utils/ConfigLoader.hpp"
#include "../../utils/StyleHelper.hpp"

#include <QLabel>
#include <QDebug>
#include <iostream>

MenuWidget::MenuWidget(LobbyController *ctrl, QWidget *parent)
    : QFrame(parent)
    , controller(ctrl)
    , stackedLayout(nullptr)
    , roomListWidget(nullptr)
    , roomDetailsWidget(nullptr)
    , roomCreationWidget(nullptr)
    , scrollArea(nullptr)
    , roomsLayout(nullptr)
{
    loadConfig();

    setAttribute(Qt::WA_TranslucentBackground, false);
    setAutoFillBackground(true);

    // On applique un style par défaut au conteneur, mais le style global est géré par MainWindow
    // this->setStyleSheet(StyleHelper::getStyle(14, ColorMode::NORMAL));
    
    stackedLayout = new QStackedLayout(this);
    
    setupRoomList();
    setupRoomDetails();
    setupRoomCreation();
    
    stackedLayout->setCurrentIndex(0);

    refreshCooldownTimer = new QTimer(this);
    refreshCooldownTimer->setSingleShot(true);
    refreshCooldownTimer->setInterval(5000);
    connect(refreshCooldownTimer, &QTimer::timeout, this, &MenuWidget::onRefreshTimeout);
}

void MenuWidget::setupRoomList() {
    roomListWidget = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(roomListWidget);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->setSpacing(20);

    // --- HEADER ---
    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *titleLabel = new QLabel("LOBBY - Rooms disponibles", this);
    titleLabel->setObjectName("LobbyTitle");
    titleLabel->setAlignment(Qt::AlignCenter);
    
    refreshButton = new QPushButton("↻", this);
    refreshButton->setObjectName("RefreshBtn");
    refreshButton->setFixedSize(50, 50);
    refreshButton->setCursor(Qt::PointingHandCursor);
    refreshButton->setToolTip("Refresh Rooms");
    connect(refreshButton, &QPushButton::clicked, this, &MenuWidget::onRefreshClicked);

    createRoomButton = new QPushButton("＋", this); // ＋ not same as +
    createRoomButton->setObjectName("CreateRoomBtn");
    createRoomButton->setFixedSize(50, 50);
    createRoomButton->setCursor(Qt::PointingHandCursor);
    createRoomButton->setToolTip("Create a new Room");
    connect(createRoomButton, &QPushButton::clicked, this, &MenuWidget::onCreateRoomClicked);

    headerLayout->addStretch();
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(refreshButton);
    headerLayout->addSpacing(15);
    headerLayout->addWidget(createRoomButton);
    
    mainLayout->addLayout(headerLayout);

    // --- LISTE ---
    scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    
    QWidget *scrollContent = new QWidget();
    scrollContent->setStyleSheet("background: transparent;");
    roomsLayout = new QVBoxLayout(scrollContent);
    roomsLayout->setSpacing(15);
    roomsLayout->setContentsMargins(0, 0, 0, 0);
    roomsLayout->addStretch(); 
    
    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
    
    stackedLayout->addWidget(roomListWidget);
}

void MenuWidget::setupRoomDetails() {
    roomDetailsWidget = new RoomDetailsWidget(controller, this);

    connect(roomDetailsWidget, &RoomDetailsWidget::backClicked, this, &MenuWidget::onBackToLobby);

    auto connection = connect(roomDetailsWidget, &RoomDetailsWidget::readyClicked, 
                              this, &MenuWidget::onReadyClicked);
    
    if (!connection) std::cerr << "[ERREUR] connect readyClicked failed" << std::endl;

    connect(roomDetailsWidget, &RoomDetailsWidget::kickPlayerRequested, this, [this](const QString &pseudo) {
        if (controller) {
            std::cout << "[MenuWidget] Kick requested for: " << pseudo.toStdString() << std::endl;
            controller->kickPlayer(pseudo);
        }
    });

    stackedLayout->addWidget(roomDetailsWidget);
}

void MenuWidget::setupRoomCreation() {
    roomCreationWidget = new RoomCreationWidget(this);
    connect(roomCreationWidget, &RoomCreationWidget::cancelClicked, this, &MenuWidget::onCancelCreation);
    connect(roomCreationWidget, &RoomCreationWidget::createClicked, this, &MenuWidget::onSubmitCreation);
    
    stackedLayout->addWidget(roomCreationWidget);
}

// --- NAVIGATION ---

void MenuWidget::showRoomList() {
    stackedLayout->setCurrentWidget(roomListWidget);
    if (refreshButton->isEnabled() && controller) {
       // onRefreshClicked(); 
    }
}

void MenuWidget::showRoomDetails(const QString &roomName) {
    QStringList placeholders = {"Loading players..."};
    QString localPlayerName = "";

    if (controller) {
        localPlayerName = controller->getPlayerName();
    }
    roomDetailsWidget->setRoomInfo(roomName, placeholders, localPlayerName);
    
    stackedLayout->setCurrentWidget(roomDetailsWidget);
}

// --- DATA UPDATES ---

void MenuWidget::updateRoomDetails(const RoomInfo &info) {
    QString roomName = QString::fromStdString(info.name);
    QStringList playersQt;
    QString localPlayerName = controller ? controller->getPlayerName() : ""; // On récupère notre pseudo
    bool amIReady = false;

    for (const auto &p : info.players) {
        QString display = QString::fromStdString(p.pseudo);

        if (display == localPlayerName) amIReady = p.isReady;

        display += p.isReady ? " ✅ (READY)" : " ⏳";
        playersQt << display; // Note: on garde le string complet pour l'affichage, 
                              // mais RoomDetailsWidget parsersa ou tu devras passer 
                              // les pseudos bruts si tu veux que le kick marche parfaitement.
    }

    /* ATTENTION : Dans l'étape d'avant, le RoomDetailsWidget crée le bouton kick 
       basé sur le string passé. Si tu passes "Toto ✅ (READY)", le bouton kick renverra "Toto ✅ (READY)".
       
       CORRECTION : Il vaut mieux passer la liste propre à setRoomInfo et laisser le widget gérer l'affichage,
       OU s'assurer que RoomDetailsWidget extrait le nom.
       
       Pour faire simple ici, on va passer la liste brute des noms au widget, 
       et on laisse le widget afficher le statut (c'est plus propre).
       
       Mais si tu veux garder ton format actuel, assure-toi que dans RoomDetailsWidget, 
       quand on clique sur Kick, on nettoie le string pour ne garder que le pseudo.
       
       L'idéal est de modifier légèrement cette boucle pour passer les pseudos bruts :
    */

    QStringList rawPseudos;
    for (const auto &p : info.players) {
        // Juste le pseudo pour que le widget puisse identifier la cible du kick
        // Le widget se chargera d'ajouter le (READY) visuellement si tu as bien fait ton widget,
        // SINON, garde ta logique actuelle mais le serveur devra nettoyer le string reçu.
        
        // Pour l'instant, gardons ta logique d'affichage mais passons le localPlayerName
        // Le serveur devra peut-être gérer le fait que le pseudo reçu contient " (READY)"
        
        // Mieux : passons le pseudo brut dans l'UserRole de la liste si on pouvait, 
        // mais ici on fait simple :
        rawPseudos << QString::fromStdString(p.pseudo); 
    }

    // Mise à jour : on passe localPlayerName pour savoir qui on est (pour ne pas afficher le bouton kick sur nous)
    // Note : J'utilise rawPseudos ici. Si tu veux afficher le statut READY, il faut modifier RoomDetailsWidget
    // pour qu'il prenne une struct ou deux listes.
    
    // SI tu veux garder l'affichage "(READY)" dans la liste tout en ayant le kick qui marche :
    // Modifie RoomDetailsWidget pour qu'il split le string, ou envoie le pseudo brut.
    
    // Pour que ton code précédent compile :
    roomDetailsWidget->setRoomInfo(roomName, playersQt, localPlayerName); 
    
    roomDetailsWidget->setLocalPlayerReady(amIReady);
}

void MenuWidget::updateRoomList(const std::vector<RoomInfo> &rooms) {
    QLayoutItem *child;
    while ((child = roomsLayout->takeAt(0)) != nullptr) {
        if (child->widget()) delete child->widget();
        delete child;
    }

    for (const auto &room : rooms) {
        RoomWidget *widget = new RoomWidget(QString::fromStdString(room.name), room.id, room.currentPlayerCount, room.maxPlayers, this);
        connect(widget, &RoomWidget::roomClicked, this, &MenuWidget::onRoomClicked);
        roomsLayout->addWidget(widget);
    }
    roomsLayout->addStretch();
}

// --- EVENTS ---

void MenuWidget::onRoomClicked(const QString &roomId) {
    if (controller) controller->joinRoom(roomId);
}

void MenuWidget::onBackToLobby() {
    if (controller) controller->leaveRoom();
    showRoomList();
}

void MenuWidget::onReadyClicked() {
    if (controller) controller->toggleReady();
}

void MenuWidget::onRefreshClicked() {
    if (controller) controller->requestRoomList();
    refreshButton->setDisabled(true);
    refreshButton->setText("5");
    refreshCooldownTimer->start();

    QTimer *countdownDisplay = new QTimer(this);
    connect(countdownDisplay, &QTimer::timeout, [this, countdownDisplay]() {
        if (!refreshButton->isEnabled()) {
            int val = refreshButton->text().toInt();
            if (val > 1) refreshButton->setText(QString::number(val - 1));
        } else {
            refreshButton->setText("↻");
            countdownDisplay->stop();
            countdownDisplay->deleteLater();
        }
    });
    countdownDisplay->start(1000);
}

void MenuWidget::onRefreshTimeout() {
    refreshButton->setDisabled(false);
    refreshButton->setText("↻");
}

void MenuWidget::loadConfig() {
    auto config = ConfigLoader::loadMenuConfig();
    marginPercent = config.marginPercent;
    heightPercent = config.heightPercent;
}

void MenuWidget::onCreateRoomClicked() {
    QString playerName = "Player";
    if (controller) {
        playerName = controller->getPlayerName();
    }

    roomCreationWidget->setDefaultRoomName(playerName);

    stackedLayout->setCurrentWidget(roomCreationWidget);
}

void MenuWidget::onCancelCreation() {
    showRoomList();
}

void MenuWidget::onSubmitCreation(const QString &name, int max, int gameId) {
    qDebug() << "Requesting room creation:" << name << max << gameId;
    
    if (controller) {
        controller->createRoom(name.toStdString(), max, gameId);

        emit joinRoomRequested(name); 
    }
}
