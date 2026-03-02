/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ChatWidget
*/

#pragma once

#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

class ChatWidget : public QWidget {
    Q_OBJECT

    public:
        explicit ChatWidget(QWidget *parent = nullptr);
        void addMessage(const QString &sender, const QString &message);
        void clearMessageHistory();

    signals:
        void messageSent(const QString &message);

    private:
        QTextEdit *_history;
        QLineEdit *_input;
        QPushButton *_sendBtn;
};
