/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** NameInputWidget
*/

#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>

class NameInputWidget : public QWidget {
    Q_OBJECT

    public:
        explicit NameInputWidget(QWidget *parent = nullptr);

    signals:
        void nameConfirmed(const QString &name);

    private:
        QLineEdit *_nameEdit;
        QPushButton *_confirmBtn;
        QLabel *_errorLabel;
        QLabel *_instructionLabel;
};
