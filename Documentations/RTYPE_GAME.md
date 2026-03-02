# Documentation R-Type Offline Demo (ECS)

Ce module implémente une version de démonstration hors-ligne (offline) du jeu R-Type. Il est construit sur une architecture **ECS (Entity Component System)** et utilise la bibliothèque **SFML** pour un rendu basé sur des primitives géométriques (rectangles), sans nécessiter d'assets graphiques externes (sprites).

## Vue d'ensemble

* **Moteur** : ECS Personnalisé (`Ecs.hpp`).
* **Rendu** : SFML
* **Gameplay** : Shoot'em up à défilement horizontal.
* **Objectif** : Survivre aux vagues d'ennemis, puis tuer le boss.

---

## Contrôles

Le mappage des touches est défini dans `PlayerInputSystem` :

| Action | Touche (Clavier) |
| :--- | :--- |
| **Mouvement** | Flèches Directionnelles (Haut, Bas, Gauche, Droite) |
| **Tirer** | Espace |
| **Quitter** | `ESC` ou fermeture de fenêtre (sur Game Over) |

---

## Architecture ECS

### 1. Composants (Components)

Les données sont stockées dans des structures simples attachées aux entités :

* **`Transform`** : Position `x, y`, rotation, échelle.
* **`Motion`** : Vélocité, masse, vitesse max.
* **`Player` / `Enemy`** : Tags pour identifier les entités et stocker leurs HP/ID.
* **`Gun` / `EnemyGun`** : Gestion des délais de tir et des patterns de projectiles.
* **`Bullet`** : Durée de vie et équipe (Player ou Enemy).
* **`RectRenderable`** : Remplace les sprites. Définit la taille (`w`, `h`), la couleur (`color`) et l'ordre d'affichage (`z`).
* **`MovementPattern`** : Logique de déplacement complexe (vagues sinusoïdales).
* **`Camera`** : Gestion de la vue (centrée sur le joueur).

### 2. Ressources (Global Context)

Données partagées accessibles par tous les systèmes :

* **`GameState`** :
    * Progression des niveaux (`level`).
    * Suivi des quotas d'élimination (`enemiesKilled` / `enemiesToKill`).
    * Gestion de l'intermission et du Boss.
* **`PlayerState`** : Points de vie (HP) et état d'invincibilité.
* **`InputManager`** : Gestion des entrées clavier.

---

## Systèmes (Logic)

Les systèmes contiennent toute la logique du jeu et s'exécutent à chaque frame.

### Gestion du Gameplay

* **`PlayerInputSystem`** : Convertit les entrées clavier en vélocité pour le joueur.
* **`PlayerBoundsSystem`** : Empêche le joueur de sortir de la fenêtre.
* **`ShootingSystem`** : Gère le tir du joueur (Cooldown : 0.20s).
* **`EnemyShootingSystem`** : Gère le tir des ennemis avec différents patterns :
    * *Pattern 0* : Tir unique droit.
    * *Pattern 1* : Tir en éventail (3 balles).
    * *Pattern 2* : Spread rapide.
    * *Pattern 3 (Boss)* : Tir circulaire (12 projectiles).

### Intelligence Artificielle et Spawning

* **`EnemySpawnerSystem`** :
    * Gère les vagues d'ennemis selon la configuration `LEVELS`.
    * Gère la difficulté progressive (réduction du délai de spawn).
    * Gère les transitions (Intermission) et l'apparition du Boss final.
* **`EnemyMovementPatternSystem`** :
    * Applique les trajectoires sinusoïdales (`std::sin`).
    * Gère le comportement de fuite si le joueur passe derrière l'ennemi.
    * Maintient le Boss sur la droite de l'écran.

### Physique et Collisions

* **`GravitySystem`** : Applique le mouvement (Position += Vélocité * dt).
* **`BulletLifetimeSystem`** : Détruit les balles après un temps donné ou hors écran.
* **`EnemyCleanupSystem`** : Détruit les ennemis qui sortent de l'écran.
* **`BulletEnemyCollisionSystem`** : Détecte l'impact Balle Joueur -> Ennemi.
* **`PlayerEnemyCollisionSystem`** : Détecte l'impact Joueur -> Ennemi (Dégâts directs).
* **`BulletPlayerCollisionSystem`** : Détecte l'impact Balle Ennemi -> Joueur.

### Rendu

* **`SpriteRenderSystem`** :
    * Dessine les entités sous forme de `sf::Sprite`.
    * Gère le tri par profondeur (Z-Index).
    * **HUD (Heads-Up Display)** : Dessine les barres de vie, la progression du niveau et les textes d'information (utilise une police système par défaut comme Arial).

---

## Configuration des Niveaux

Les niveaux sont définis dans la constante `LEVELS`. Chaque niveau contient un quota d'ennemis à tuer et une liste de "Blueprints" d'ennemis disponibles.

### Types d'ennemis (`EnemyKind`)
1.  **Basic** : Lent, tir droit.
2.  **Fast** : Rapide, foncé, peu de PV.
3.  **FanShooter** : Tir en éventail.
4.  **SineShooter** : Mouvement sinusoïdal.
5.  **Boss** : Apparaît après le dernier niveau. Gros rectangle violet, beaucoup de PV, tirs circulaires.

---

## Détails Techniques

* **Fallback Font** : Le système tente de charger des polices système (`/Library/Fonts/Arial.ttf`, etc.) pour afficher le texte sans dépendance locale.
* **Hitbox** : Les collisions sont calculées via une méthode `overlap` simple (AABB - Axis Aligned Bounding Box) basée sur la taille du `RectRenderable`.
* **Boss Logic** : Le boss est une entité unique créée manuellement dans le `EnemySpawnerSystem` une fois tous les niveaux terminés.