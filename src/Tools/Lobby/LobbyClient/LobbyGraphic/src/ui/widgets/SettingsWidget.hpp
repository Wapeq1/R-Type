/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** SettingsWidget
*/

#pragma once

#include <QLabel>
#include <QWidget>
#include <QSlider>
#include <QComboBox>
#include <QPushButton>
#include "../../utils/StyleHelper.hpp"

class SettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SettingsWidget(QWidget *parent = nullptr);

signals:
    void settingsChanged(int fontSize, ColorMode mode);
    void closeClicked();

private:
    void setupUI();
    void applySettings(); // Émet le signal

    QSlider *fontSizeSlider;
    QLabel *fontSizeLabel;
    QComboBox *colorModeCombo;
    QPushButton *closeBtn;
};
