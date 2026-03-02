/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LoadingOverlay Implementation
*/

#include "LoadingOverlay.hpp"
#include <QEvent>
#include <QGraphicsDropShadowEffect>

LoadingOverlay::LoadingOverlay(QWidget *parent) : QWidget(parent)
{
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(0, 0, 0, 180));
    setAutoFillBackground(true);
    setPalette(pal);

    setAttribute(Qt::WA_TransparentForMouseEvents, false); 

    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(20);

    _iconLabel = new QLabel(this);
    _iconLabel->setAlignment(Qt::AlignCenter);
    _iconLabel->setStyleSheet("background: transparent; border: none;");

    _loadingMovie = new QMovie(":/loading.gif"); 
    if (_loadingMovie->isValid()) {
        _loadingMovie->setScaledSize(QSize(64, 64));
        _iconLabel->setMovie(_loadingMovie);
    } else {
        _iconLabel->setText("⏳"); 
        _iconLabel->setStyleSheet("font-size: 48px; background: transparent; border: none; color: white;");
    }
    layout->addWidget(_iconLabel);

    _statusLabel = new QLabel("Loading...", this);
    _statusLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold; background: transparent; border: none;");
    _statusLabel->setAlignment(Qt::AlignCenter);

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(10);
    shadow->setColor(QColor(0, 0, 0, 255));
    shadow->setOffset(0, 2);
    _statusLabel->setGraphicsEffect(shadow);

    layout->addWidget(_statusLabel);

    if (parent) {
        parent->installEventFilter(this);
        resize(parent->size());
    }

    hide();
}

void LoadingOverlay::showMessage(const QString &msg)
{
    _statusLabel->setText(msg);
    
    if (parentWidget()) {
        resize(parentWidget()->size());
    }
    
    if (_loadingMovie && _loadingMovie->isValid()) {
        _loadingMovie->start();
    }
    
    show();
    raise();
}

void LoadingOverlay::stop()
{
    if (_loadingMovie && _loadingMovie->isValid()) {
        _loadingMovie->stop();
    }
    hide();
}

bool LoadingOverlay::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == parent() && ev->type() == QEvent::Resize) {
        resize(parentWidget()->size());
    }
    return QWidget::eventFilter(obj, ev);
}
