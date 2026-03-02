/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LoadingOverlay Header
*/

#pragma once

#include <QWidget>
#include <QLabel>
#include <QMovie>
#include <QVBoxLayout>

class LoadingOverlay : public QWidget {
    Q_OBJECT

    public:
        /**
         * @brief Constructeur
         * @param parent Le widget que l'overlay doit recouvrir (généralement MainWindow)
         */
        explicit LoadingOverlay(QWidget *parent = nullptr);
        ~LoadingOverlay() = default;

        /**
         * @brief Affiche l'overlay avec un message
         * @param msg Le texte à afficher (ex: "Connecting...")
         */
        void showMessage(const QString &msg);

        /**
         * @brief Cache l'overlay et arrête l'animation
         */
        void stop();

    protected:
        /**
         * @brief Surcharge pour s'assurer que l'overlay suit la taille du parent
         */
        bool eventFilter(QObject *obj, QEvent *ev) override;

    private:
        QLabel *_statusLabel;
        QLabel *_iconLabel;
        QMovie *_loadingMovie; // Pour le GIF de chargement
};
