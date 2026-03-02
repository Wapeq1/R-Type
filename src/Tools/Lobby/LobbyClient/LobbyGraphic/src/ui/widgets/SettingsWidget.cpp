/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** SettingsWidget Cleaned
*/

#include "SettingsWidget.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>


SettingsWidget::SettingsWidget(QWidget *parent) : QWidget(parent) {
    setupUI();

    connect(fontSizeSlider, &QSlider::valueChanged, this, [this](int val) {
        fontSizeLabel->setText(QString::number(val) + "px");
        applySettings(); // Applique en direct
    });

    connect(colorModeCombo, &QComboBox::currentIndexChanged, this, [this]() {
        applySettings();
    });

    connect(closeBtn, &QPushButton::clicked, this, &SettingsWidget::closeClicked);
}

void SettingsWidget::setupUI() {
    // SUPPRIMÉ : setStyleSheet(...); -> C'est géré par StyleHelper maintenant

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    QFrame *container = new QFrame(this);
    container->setObjectName("SettingsContainer"); // ID pour le CSS background
    container->setFixedSize(400, 300);
    
    auto *cLayout = new QVBoxLayout(container);
    cLayout->setSpacing(20);
    cLayout->setContentsMargins(30, 30, 30, 30);

    QLabel *title = new QLabel("SETTINGS", container);
    title->setAlignment(Qt::AlignCenter);
    // On garde la taille font-size ici car c'est un titre spécifique, 
    // mais la couleur est gérée par le CSS global
    title->setStyleSheet("font-size: 24px;"); 
    cLayout->addWidget(title);

    // --- Font Size Section ---
    QLabel *lblSize = new QLabel("Text Size:", container);
    fontSizeLabel = new QLabel("14px", container);
    
    QHBoxLayout *sizeLayout = new QHBoxLayout();
    fontSizeSlider = new QSlider(Qt::Horizontal, container);
    fontSizeSlider->setRange(10, 24);
    fontSizeSlider->setValue(14);
    fontSizeSlider->setCursor(Qt::PointingHandCursor);
    
    sizeLayout->addWidget(lblSize);
    sizeLayout->addWidget(fontSizeSlider);
    sizeLayout->addWidget(fontSizeLabel);
    cLayout->addLayout(sizeLayout);

    // --- Color Mode Section ---
    QLabel *lblColor = new QLabel("Color Mode:", container);
    colorModeCombo = new QComboBox(container);
    colorModeCombo->setCursor(Qt::PointingHandCursor);
    // Les items
    colorModeCombo->addItem("Normal", (int)ColorMode::NORMAL);
    colorModeCombo->addItem("Protanopia (Red-Blind)", (int)ColorMode::PROTANOPIA);
    colorModeCombo->addItem("Deuteranopia (Green-Blind)", (int)ColorMode::DEUTERANOPIA);
    colorModeCombo->addItem("Tritanopia (Blue-Blind)", (int)ColorMode::TRITANOPIA);

    // SUPPRIMÉ : colorModeCombo->setStyleSheet(...) -> Géré par StyleHelper (QComboBox)

    cLayout->addWidget(lblColor);
    cLayout->addWidget(colorModeCombo);

    cLayout->addStretch();

    // --- Close Button ---
    closeBtn = new QPushButton("Close", container);
    closeBtn->setObjectName("SettingsCloseBtn"); // ID CRITIQUE pour avoir le style rouge/pastel
    closeBtn->setCursor(Qt::PointingHandCursor);
    cLayout->addWidget(closeBtn);

    layout->addWidget(container);
}

void SettingsWidget::applySettings() {
    int size = fontSizeSlider->value();
    ColorMode mode = (ColorMode)colorModeCombo->currentData().toInt();
    
    emit settingsChanged(size, mode);
}
