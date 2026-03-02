/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MainWindow Implementation
*/

#include "MainWindow.hpp"
#include "../widgets/BackgroundWidget.hpp"
#include "../widgets/MenuWidget.hpp"
#include "../widgets/NameInputWidget.hpp"
#include "../widgets/LoadingOverlay.hpp"
#include "../../controllers/LobbyController.hpp"
#include "../../utils/StyleHelper.hpp"

#include <QDebug>
#include <QMessageBox>
#include <QApplication>

MainWindow::MainWindow(LobbyController *ctrl, QWidget *parent)
    : QWidget(parent)
    , background(nullptr)
    , menu(nullptr)
    , nameInput(nullptr)
    , loader(nullptr)
    , controller(ctrl)
{
    setWindowTitle("R-Type Lobby");
    resize(1280, 720);

    background = new BackgroundWidget(this);
    background->lower();

    menu = new MenuWidget(controller, this);
    menu->hide();

    nameInput = new NameInputWidget(this);

    loader = new LoadingOverlay(this);

    settingsWidget = new SettingsWidget(this);
    settingsWidget->hide();

    // Settings
    connect(settingsWidget, &SettingsWidget::settingsChanged, this, [](int size, ColorMode mode) {
        qApp->setStyleSheet(StyleHelper::getStyle(size, mode));
    });
    connect(settingsWidget, &SettingsWidget::closeClicked, this, [this]() {
        settingsWidget->hide();
        isSettingsOpen = false;
    });

    settingsBtn = new QPushButton("⚙", this);
    settingsBtn->setObjectName("SettingsBtn");
    settingsBtn->setCursor(Qt::PointingHandCursor);
    settingsBtn->setStyleSheet(
        "QPushButton { background-color: rgba(0,0,0,0.5); color: white; font-size: 24px; border-radius: 20px; border: 2px solid #555; }"
        "QPushButton:hover { background-color: rgba(255,255,255,0.2); border-color: white; }"
    );
    settingsBtn->setFixedSize(40, 40);

    connect(settingsBtn, &QPushButton::clicked, this, [this]() {
        isSettingsOpen = !isSettingsOpen;
        if (isSettingsOpen) {
            settingsWidget->raise();
            settingsWidget->show();
        } else {
            settingsWidget->hide();
        }
    });

    // Applique le style par défaut au démarrage
    qApp->setStyleSheet(StyleHelper::getStyle(14, ColorMode::NORMAL));

    resizeEvent(nullptr);

    connect(nameInput, &NameInputWidget::nameConfirmed, this, &MainWindow::onNameEntered);

    if (controller) {
        connect(controller, &LobbyController::roomJoined, this, &MainWindow::onRoomJoined);

        connect(controller, &LobbyController::roomInfoUpdated, this, &MainWindow::onRoomInfoUpdated);

        connect(controller, &LobbyController::gameStarted, this, &MainWindow::onGameStarted);

        connect(controller, &LobbyController::roomListUpdated, menu, &MenuWidget::updateRoomList);

        connect(controller, &LobbyController::presenceConfirmed, this, &MainWindow::onPresenceConfirmed);

        connect(controller, &LobbyController::connectionFailed, this, [this](const QString &reason) {
            loader->stop();
            QMessageBox::warning(this, "Connection Error", reason);
            // Optionnel : réactiver le nameInput pour réessayer
            nameInput->setDisabled(false);
        });

        connect(controller, &LobbyController::roomLeft, this, [this]() {
            qDebug() << "[MainWindow] roomLeft signal received - returning to room list";
            
            if (menu) {
                menu->showRoomList();
                menu->raise();
            }

            if (controller) {
                controller->requestRoomList();
            }
        });

        connect(controller, &LobbyController::kickedNotification, this,
            [this](const QString &reason) {

                QString message = reason.isEmpty()
                    ? QStringLiteral("The owner of the room kicked you.")
                    : reason;

                QMessageBox::warning(
                    this,
                    "Kicked",
                    "<font color='black'>You have been kicked from the room</font>"
                );
            }
        );

        connect(menu, &MenuWidget::joinRoomRequested, this, [this](const QString &roomName) {
            loader->showMessage("Joining " + roomName + "...");
        });
    }
}

void MainWindow::onNameEntered(const QString &name)
{
    qDebug() << "Player Name set to:" << name;

    // On bloque l'interface avec le loader en attendant la réponse du serveur
    loader->showMessage("Connecting to Server...");

    if (controller) {
        controller->presence(name.toStdString());
    }
}

void MainWindow::onPresenceConfirmed()
{
    qDebug() << "Presence confirmed by server";
    
    loader->stop();
    nameInput->hide();
    nameInput->setDisabled(true);
    
    menu->show();
    menu->raise();

    menu->showRoomList(); 
    
    resizeEvent(nullptr);
}

void MainWindow::onRoomJoined(const QString &roomName)
{
    qDebug() << "Room joined successfully (" << roomName << "), switching UI.";

    loader->stop();

    if (menu) {
        menu->showRoomDetails(roomName);
    }
}

void MainWindow::onRoomInfoUpdated(const RoomInfo &info)
{
    // Si le menu n'est pas visible, c'est qu'on est peut-être encore en chargement, 
    // mais on force l'update quand même.
    if (menu) {
        // Tu devras implémenter cette méthode dans MenuWidget (voir étape suivante)
        menu->updateRoomDetails(info);
    }
}

void MainWindow::onGameStarted(int port)
{
    qDebug() << "GAME STARTING ON PORT" << port << "- closing lobby UI";
    loader->stop(); // Sécurité
    // Ferme la fenêtre pour laisser le Core démarrer le jeu sur le thread principal.
    close();
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    if (background)
        background->setGeometry(0, 0, width(), height());

    int w = width();
    int h = height();

    if (nameInput) {
        int inputW = 400;
        int inputH = 300;
        int x = (w - inputW) / 2;
        int y = (h - inputH) / 2;
        nameInput->setGeometry(x, y, inputW, inputH);

        // Si le loader n'est pas là, l'input est au dessus
        if (!loader || !loader->isVisible())
            nameInput->raise(); 
    }

    if (menu) {
        int hMargin = static_cast<int>(w * menu->getMarginPercent());
        int menuWidth = w - (2 * hMargin);
        int menuHeight = static_cast<int>(h * menu->getHeightPercent());
        int menuY = (h - menuHeight) / 2;
        menu->setGeometry(hMargin, menuY, menuWidth, menuHeight);
    }

    if (loader) {
        loader->resize(w, h);
        if (loader->isVisible())
            loader->raise(); // Toujours tout au dessus
    }

    if (settingsBtn) {
        int btnMargin = 20;
        int btnSize = 40;
        settingsBtn->setGeometry(w - btnSize - btnMargin, h - btnSize - btnMargin, btnSize, btnSize);
        settingsBtn->raise();
    }

    if (settingsWidget) {
        settingsWidget->resize(w, h);
        if (settingsWidget->isVisible()) settingsWidget->raise();
    }

    QWidget::resizeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *ev)
{
    if (controller)
        controller->shutdown();
    ev->accept();
}
