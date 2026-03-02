/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ChatWidget
*/

#include "ChatWidget.hpp"
#include <QHBoxLayout>
#include <QDateTime>

ChatWidget::ChatWidget(QWidget *parent) : QWidget(parent) {
    setObjectName("ChatWidget");
    setFixedSize(500, 150); // Taille fixe ou dynamique selon tes goûts
    // setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(10);

    // Zone d'historique (Lecture seule)
    _history = new QTextEdit(this);
    _history->setObjectName("ChatHistory");
    _history->setReadOnly(true);
    _history->setFocusPolicy(Qt::NoFocus); 
    layout->addWidget(_history);

    // Zone d'input
    auto *inputLayout = new QHBoxLayout();
    _input = new QLineEdit(this);
    _input->setObjectName("ChatInput");
    _input->setPlaceholderText("Type message...");
    
    _sendBtn = new QPushButton("Send", this);
    _sendBtn->setObjectName("ChatSendBtn");
    _sendBtn->setCursor(Qt::PointingHandCursor);

    inputLayout->addWidget(_input);
    inputLayout->addWidget(_sendBtn);
    layout->addLayout(inputLayout);

    // Connexions
    connect(_sendBtn, &QPushButton::clicked, this, [this]() {
        QString text = _input->text().trimmed();
        if (!text.isEmpty()) {
            emit messageSent(text);
            _input->clear();
        }
    });

    connect(_input, &QLineEdit::returnPressed, _sendBtn, &QPushButton::click);
}

void ChatWidget::addMessage(const QString &sender, const QString &message) {
    QString time = QDateTime::currentDateTime().toString("HH:mm");
    
    // Petit formatage HTML pour la couleur
    QString formatted = QString("<span style='color: #888; font-size: 12px;'>[%1]</span> "
                                "<b>%2:</b> %3")
                                .arg(time)
                                .arg(sender)
                                .arg(message);
    
    _history->append(formatted);
}

void ChatWidget::clearMessageHistory() {
    _history->clear();
}
