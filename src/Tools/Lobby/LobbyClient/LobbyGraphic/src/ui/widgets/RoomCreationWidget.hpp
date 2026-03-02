#pragma once

#include <QWidget>
#include <QSpinBox>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QGraphicsOpacityEffect>
#include <QMap>
#include <vector>

struct GameData {
    int id;
    QString name;
    QString imagePath;
};

// Label cliquable simple
class ClickableLabel : public QLabel {
    Q_OBJECT
public:
    explicit ClickableLabel(QWidget* parent = nullptr) : QLabel(parent) {}
signals:
    void clicked();
protected:
    void mousePressEvent(QMouseEvent*) override { emit clicked(); }
};

class RoomCreationWidget : public QWidget {
    Q_OBJECT

public:
    explicit RoomCreationWidget(QWidget *parent = nullptr);
    void setDefaultRoomName(const QString &playerName);

signals:
    void createClicked(const QString &roomName, int maxPlayers, int gameId);
    void cancelClicked();

private:
    void setupUI();
    void setupStyle();
    void initGames();
    
    // Nouvelle logique stable
    void updateView(bool instant = true); // instant = sans animation
    void startAnimation(int direction);
    int getCircularIndex(int index, int offset, int size);

    std::vector<GameData> _games;
    QMap<int, QPixmap> _pixmapCache; // Cache pour les images
    
    int _currentIndex; 
    bool _isAnimating;
    bool _isPrivate;

    // UI Elements
    QLineEdit *nameInput;
    QLabel *errorLabel;
    QSpinBox *maxPlayersSpin;
    QPushButton *togglePrivateBtn;
    QPushButton *createBtn;
    QPushButton *cancelBtn;

    QFrame *carouselContainer;
    QLabel *gameNameLabel;

    // 5 Labels FIXES (Ils ne changent jamais de nom de variable)
    // [FarLeft] [Left] [Center] [Right] [FarRight]
    ClickableLabel *lblFarLeft;
    ClickableLabel *lblLeft;
    ClickableLabel *lblCenter;
    ClickableLabel *lblRight;
    ClickableLabel *lblFarRight;

    // Effets (liés aux labels fixes)
    QGraphicsOpacityEffect *opFarLeft;
    QGraphicsOpacityEffect *opLeft;
    QGraphicsOpacityEffect *opCenter;
    QGraphicsOpacityEffect *opRight;
    QGraphicsOpacityEffect *opFarRight;
};
