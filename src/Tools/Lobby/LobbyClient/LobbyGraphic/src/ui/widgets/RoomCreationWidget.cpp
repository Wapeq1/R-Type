/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** RoomCreationWidget Implementation
*/

#include "RoomCreationWidget.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QRegularExpression>
#include <QPixmap>
#include <QDebug>
#include <QStyle>
#include <QTimer>
#include "../../utils/StyleHelper.hpp"

// --- POSITIONS FIXES ---
static const QRect POS_FAR_LEFT(-60, 40, 40, 40);  // Hors champ gauche
static const QRect POS_LEFT(70, 30, 70, 70);       // Gauche visible
static const QRect POS_CENTER(160, 10, 100, 100);  // Centre (Héros)
static const QRect POS_RIGHT(280, 30, 70, 70);     // Droite visible
static const QRect POS_FAR_RIGHT(440, 40, 40, 40); // Hors champ droite

RoomCreationWidget::RoomCreationWidget(QWidget *parent)
    : QWidget(parent)
    , _currentIndex(0)
    , _isAnimating(false)
    , _isPrivate(false)
{
    initGames();
    setupUI();
    
    // Placement initial
    updateView(true);

    // --- CONNEXIONS STABLES (On ne les déconnecte JAMAIS) ---
    // Le bouton gauche appellera TOUJOURS "Reculer"
    connect(lblLeft, &ClickableLabel::clicked, this, [this]() { startAnimation(-1); });
    // Le bouton droit appellera TOUJOURS "Avancer"
    connect(lblRight, &ClickableLabel::clicked, this, [this]() { startAnimation(1); });

    // Reste du formulaire
    connect(createBtn, &QPushButton::clicked, this, [this]() {
        QString name = nameInput->text().trimmed();
        static QRegularExpression regex("^[a-zA-Z0-9_]+$");
        if (name.isEmpty() || !regex.match(name).hasMatch()) {
             nameInput->setStyleSheet(nameInput->styleSheet() + "border: 2px solid #FF5555;");
             errorLabel->show();
        } else {
            emit createClicked(name, maxPlayersSpin->value(), _games[_currentIndex].id);
        }
    });
    connect(cancelBtn, &QPushButton::clicked, this, &RoomCreationWidget::cancelClicked);
    
    connect(togglePrivateBtn, &QPushButton::clicked, this, [this]() {
        _isPrivate = !_isPrivate;
        togglePrivateBtn->setText(_isPrivate ? "ON" : "OFF");
        togglePrivateBtn->setProperty("state", _isPrivate ? "on" : "off");
        togglePrivateBtn->style()->unpolish(togglePrivateBtn);
        togglePrivateBtn->style()->polish(togglePrivateBtn);
    });
}

void RoomCreationWidget::initGames() {
    _games.clear();
    _games.push_back({1, "R-Type", ":/rtype.png"});
    _games.push_back({2, "Flappy Bird", ":/flappy_bird.png"});
    _games.push_back({1, "R-Type", ":/rtype.png"});
    _games.push_back({2, "Flappy Bird", ":/flappy_bird.png"});
    // _games.push_back({3, "Space-Type", ":/clochette.png"});
    
    std::vector<GameData> sourceGames = _games; 

    while (_games.size() < 4) {
        for (const auto& g : sourceGames) {
            _games.push_back(g);
            if (_games.size() >= 4) break;
        }
    }

    // Pré-chargement des Pixmaps (Cache)
    for (const auto& game : _games) {
        if (!_pixmapCache.contains(game.id)) {
            QPixmap p(game.imagePath);
            if (p.isNull()) {
                // Image fallback (carré vide transparent ou couleur)
                p = QPixmap(100, 100);
                p.fill(Qt::transparent);
            }
            _pixmapCache[game.id] = p;
        }
    }
}

int RoomCreationWidget::getCircularIndex(int index, int offset, int size) {
    int res = (index + offset) % size;
    if (res < 0) res += size;
    return res;
}

// Cette fonction place tout le monde à sa place théorique
// Elle met aussi à jour les IMAGES selon _currentIndex
void RoomCreationWidget::updateView(bool instant) {
    if (!instant) return; // Si pas instant, c'est géré par l'anim

    // 1. Reset Positions Géométriques
    lblFarLeft->setGeometry(POS_FAR_LEFT);
    lblLeft->setGeometry(POS_LEFT);
    lblCenter->setGeometry(POS_CENTER);
    lblRight->setGeometry(POS_RIGHT);
    lblFarRight->setGeometry(POS_FAR_RIGHT);

    // 2. Reset Opacités
    opFarLeft->setOpacity(0.0);
    opLeft->setOpacity(0.6);
    opCenter->setOpacity(1.0);
    opRight->setOpacity(0.6);
    opFarRight->setOpacity(0.0);

    // 3. Mise à jour des IMAGES (Le cœur du système "Illusion")
    // On regarde quel jeu doit être à quelle place relative
    int idxFarLeft  = getCircularIndex(_currentIndex, -2, _games.size());
    int idxLeft     = getCircularIndex(_currentIndex, -1, _games.size());
    int idxCenter   = _currentIndex;
    int idxRight    = getCircularIndex(_currentIndex, 1, _games.size());
    int idxFarRight = getCircularIndex(_currentIndex, 2, _games.size());

    lblFarLeft->setPixmap(_pixmapCache[_games[idxFarLeft].id]);
    lblLeft->setPixmap(_pixmapCache[_games[idxLeft].id]);
    lblCenter->setPixmap(_pixmapCache[_games[idxCenter].id]);
    lblRight->setPixmap(_pixmapCache[_games[idxRight].id]);
    lblFarRight->setPixmap(_pixmapCache[_games[idxFarRight].id]);

    // 4. Texte
    gameNameLabel->setText(_games[_currentIndex].name);
    
    // 5. Z-Order
    lblCenter->raise();
}

void RoomCreationWidget::startAnimation(int direction) {
    if (_isAnimating) return;
    _isAnimating = true;

    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    int d = 300; // Durée

    // Helpers
    auto move = [](QObject* t, QRect start, QRect end, int d) {
        auto *a = new QPropertyAnimation(t, "geometry");
        a->setDuration(d); a->setStartValue(start); a->setEndValue(end);
        a->setEasingCurve(QEasingCurve::InOutQuad); return a;
    };
    auto fade = [](QObject* t, qreal start, qreal end, int d) {
        auto *a = new QPropertyAnimation(t, "opacity");
        a->setDuration(d); a->setStartValue(start); a->setEndValue(end); return a;
    };

    if (direction == 1) { // SUIVANT (Vers la Gauche visuellement, items viennent de droite)
        
        // Tout le monde se décale d'un cran vers la GAUCHE
        
        // FarLeft sort -> disparait
        // Left devient FarLeft
        group->addAnimation(move(lblLeft, POS_LEFT, POS_FAR_LEFT, d));
        group->addAnimation(fade(opLeft, 0.6, 0.0, d));

        // Center devient Left
        group->addAnimation(move(lblCenter, POS_CENTER, POS_LEFT, d));
        group->addAnimation(fade(opCenter, 1.0, 0.6, d));

        // Right devient Center
        group->addAnimation(move(lblRight, POS_RIGHT, POS_CENTER, d));
        group->addAnimation(fade(opRight, 0.6, 1.0, d));

        // FarRight devient Right
        group->addAnimation(move(lblFarRight, POS_FAR_RIGHT, POS_RIGHT, d));
        group->addAnimation(fade(opFarRight, 0.0, 0.6, d));

        // Z-Order: Celui qui va au centre passe devant
        lblRight->raise();

    } else { // PRECEDENT (Vers la Droite visuellement)

        // Tout le monde se décale vers la DROITE

        // FarRight sort -> disparait
        // Right devient FarRight
        group->addAnimation(move(lblRight, POS_RIGHT, POS_FAR_RIGHT, d));
        group->addAnimation(fade(opRight, 0.6, 0.0, d));

        // Center devient Right
        group->addAnimation(move(lblCenter, POS_CENTER, POS_RIGHT, d));
        group->addAnimation(fade(opCenter, 1.0, 0.6, d));

        // Left devient Center
        group->addAnimation(move(lblLeft, POS_LEFT, POS_CENTER, d));
        group->addAnimation(fade(opLeft, 0.6, 1.0, d));

        // FarLeft devient Left
        group->addAnimation(move(lblFarLeft, POS_FAR_LEFT, POS_LEFT, d));
        group->addAnimation(fade(opFarLeft, 0.0, 0.6, d));

        lblLeft->raise();
    }

    // Animation Texte
    QPropertyAnimation *textFade = new QPropertyAnimation(gameNameLabel->graphicsEffect(), "opacity");
    textFade->setDuration(d/2); textFade->setStartValue(1.0); textFade->setEndValue(0.0);
    group->addAnimation(textFade);

    connect(group, &QAbstractAnimation::finished, this, [this, direction, group]() {
        // 1. On met à jour l'index LOGIQUE
        if (direction == 1) _currentIndex++;
        else _currentIndex--;
        
        // Bouclage
        if (_currentIndex < 0) _currentIndex = (int)_games.size() - 1;
        if (_currentIndex >= (int)_games.size()) _currentIndex = 0;

        // 2. LE RESET MAGIQUE
        // On remet instantanément les widgets à leurs places d'origine
        // ET on met à jour les images pour qu'elles correspondent à la nouvelle réalité.
        // Visuellement : lblRight (qui contenait Jeu B) est arrivé au centre.
        // Reset : lblRight retourne à droite (avec Jeu C), lblCenter prend l'image de Jeu B.
        // L'utilisateur ne voit rien car c'est instantané.
        updateView(true);

        // Texte Fade In
        QPropertyAnimation *textIn = new QPropertyAnimation(gameNameLabel->graphicsEffect(), "opacity");
        textIn->setDuration(200); textIn->setStartValue(0.0); textIn->setEndValue(1.0);
        textIn->start(QAbstractAnimation::DeleteWhenStopped);

        _isAnimating = false;
        group->deleteLater();
    });

    group->start();
}

void RoomCreationWidget::setDefaultRoomName(const QString &playerName) {
    nameInput->setText(playerName + "Room");
}

void RoomCreationWidget::setupUI() {
auto *mainLayout = new QVBoxLayout(this);
    
    // Titre
    QLabel *mainTitle = new QLabel("Lobby creation", this);
    mainTitle->setObjectName("MainTitle");
    mainLayout->addWidget(mainTitle, 0, Qt::AlignLeft);
    
    // Conteneur
    QFrame *container = new QFrame(this); 
    container->setObjectName("Container");
    container->setFixedWidth(600);
    
    auto *cLayout = new QVBoxLayout(container); 
    cLayout->setContentsMargins(40, 20, 40, 30); 
    cLayout->setSpacing(20);

    cLayout->addWidget(new QLabel("Lobby Creation", container), 0, Qt::AlignCenter);
    QFrame *line = new QFrame(); line->setFrameShape(QFrame::HLine); line->setObjectName("Separator");
    cLayout->addWidget(line);

    QGridLayout *grid = new QGridLayout(); grid->setSpacing(20); grid->setColumnStretch(1, 1);

    // Inputs
    grid->addWidget(new QLabel("Room Name :", container), 0, 0);
    nameInput = new QLineEdit(container); 
    // Plus de style inline ici
    grid->addWidget(nameInput, 0, 1);
    
    errorLabel = new QLabel("Error", container); 
    errorLabel->setObjectName("ErrorLabel");
    errorLabel->hide(); 
    grid->addWidget(errorLabel, 1, 1);

    grid->addWidget(new QLabel("Max player :", container), 2, 0);
    maxPlayersSpin = new QSpinBox(container); maxPlayersSpin->setRange(1, 4); maxPlayersSpin->setValue(4);
    grid->addWidget(maxPlayersSpin, 2, 1);

    grid->addWidget(new QLabel("Game :", container), 3, 0);
    gameNameLabel = new QLabel("R-Type", container);
    gameNameLabel->setStyleSheet("color: cyan; font-weight: bold; font-size: 18px;");

    QGraphicsOpacityEffect *textOp = new QGraphicsOpacityEffect(gameNameLabel);
    textOp->setOpacity(1.0);
    gameNameLabel->setGraphicsEffect(textOp);

    grid->addWidget(gameNameLabel, 3, 1);

    // --- CAROUSEL SETUP ---
    carouselContainer = new QFrame(container);
    carouselContainer->setFixedSize(460, 140); 
    carouselContainer->setStyleSheet("background: transparent;");

    auto createLbl = [this](QGraphicsOpacityEffect*& effect) {
        ClickableLabel *l = new ClickableLabel(carouselContainer);
        l->setScaledContents(true); l->setCursor(Qt::PointingHandCursor);
        l->setStyleSheet("background-color: rgba(0,0,0,0.2); border-radius: 12px; border: 2px solid #666;");
        effect = new QGraphicsOpacityEffect(l);
        l->setGraphicsEffect(effect);
        return l;
    };

    lblFarLeft = createLbl(opFarLeft);
    lblLeft    = createLbl(opLeft);
    lblCenter  = createLbl(opCenter);
    lblRight   = createLbl(opRight);
    lblFarRight= createLbl(opFarRight);

    grid->addWidget(carouselContainer, 4, 1);

    // Toggle
    grid->addWidget(new QLabel("On request :", container), 5, 0);
    togglePrivateBtn = new QPushButton("OFF", container);
    togglePrivateBtn->setCheckable(true); togglePrivateBtn->setFixedSize(100, 35); 
    togglePrivateBtn->setObjectName("ToggleBtn");
    togglePrivateBtn->setProperty("state", "off");
    grid->addWidget(togglePrivateBtn, 5, 1, Qt::AlignLeft);

    cLayout->addLayout(grid);

    // Btns
    QHBoxLayout *btns = new QHBoxLayout();
    cancelBtn = new QPushButton("Cancel", container); cancelBtn->setObjectName("CancelBtn");
    createBtn = new QPushButton("Create", container); createBtn->setObjectName("CreateBtn");
    btns->addWidget(cancelBtn); btns->addWidget(createBtn);
    cLayout->addLayout(btns);

    mainLayout->addStretch(); mainLayout->addWidget(container, 0, Qt::AlignCenter); mainLayout->addStretch();
}

void RoomCreationWidget::setupStyle()
{
}
