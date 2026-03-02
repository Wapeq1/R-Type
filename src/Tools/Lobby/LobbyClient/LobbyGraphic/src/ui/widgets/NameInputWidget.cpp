/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** NameInputWidget
*/

#include "NameInputWidget.hpp"
#include <QRegularExpression>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include "../../utils/StyleHelper.hpp"

NameInputWidget::NameInputWidget(QWidget *parent) : QWidget(parent) {
auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QFrame *container = new QFrame(this);
    
    auto *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(40, 40, 40, 40);
    containerLayout->setSpacing(20);
    containerLayout->setAlignment(Qt::AlignCenter);

    // Title
    _instructionLabel = new QLabel("ENTER YOUR PLAYER NAME", container);
    _instructionLabel->setStyleSheet("font-size: 23px; font-weight: bold; background: transparent; border: none;");
    _instructionLabel->setAlignment(Qt::AlignCenter);

    // Name Box
    _nameEdit = new QLineEdit(container);
    _nameEdit->setPlaceholderText("Player Name...");
    _nameEdit->setFixedWidth(300);
    _nameEdit->setAlignment(Qt::AlignCenter);

    // Error
    _errorLabel = new QLabel(container);
    _errorLabel->setObjectName("ErrorLabel"); // ID Helper
    _errorLabel->setAlignment(Qt::AlignCenter);
    _errorLabel->hide(); 

    // Confirm buton
    _confirmBtn = new QPushButton("CONFIRM NAME", container);
    _confirmBtn->setStyleSheet("QPushButton { padding: 10px 20px; font-size: 18px; color: white; background-color: #4CAF50; border-radius: 5px; border: none; } QPushButton:hover { background-color: #45a049; }");
    _confirmBtn->setCursor(Qt::PointingHandCursor);
    _confirmBtn->setFixedWidth(300);

    containerLayout->addWidget(_instructionLabel);
    containerLayout->addSpacing(10);
    containerLayout->addWidget(_nameEdit);
    containerLayout->addWidget(_errorLabel);
    containerLayout->addSpacing(15);
    containerLayout->addWidget(_confirmBtn);

    mainLayout->addWidget(container);

    connect(_confirmBtn, &QPushButton::clicked, this, [this]() {
        QString name = _nameEdit->text().trimmed();
        static QRegularExpression regex("^[a-zA-Z0-9]+$");

        if (name.isEmpty()) {
            _errorLabel->setText("Name cannot be empty!");
            _errorLabel->show();
            _nameEdit->setStyleSheet(_nameEdit->styleSheet() + "border: 2px solid #FF5555;");
        } 
        else if (!regex.match(name).hasMatch()) {
            _errorLabel->setText("Only letters and numbers allowed!");
            _errorLabel->show();
            _nameEdit->setStyleSheet(_nameEdit->styleSheet() + "border: 2px solid #FF5555;");
        } 
        else {
            emit nameConfirmed(name);
        }
    });

    connect(_nameEdit, &QLineEdit::textChanged, this, [this]() {
        _errorLabel->hide();
        _nameEdit->setStyleSheet("");
    });

    connect(_nameEdit, &QLineEdit::returnPressed, _confirmBtn, &QPushButton::click);
}
