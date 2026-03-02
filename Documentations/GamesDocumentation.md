# Documentation des jeux (dossier `src/Games`)

Ce document décrit l’organisation du dossier des jeux, leur intégration au moteur ECS, la structure attendue pour ajouter un nouveau jeu, ainsi que des exemples d’utilisation (construction, exécution, extensions).

---

## 1) Organisation générale

Le dossier `src/Games/` contient les jeux construits au-dessus du moteur ECS. Chaque jeu vit dans son propre sous-dossier avec ses sources, assets et configuration de build.

Structure type:
- `src/Games/blueprint.md` — aperçu rapide de l’arborescence des jeux.
- `src/Games/<game_name>/` — dossier d’un jeu spécifique.
  - `CMakeLists.txt` — cible exécutable et liens vers l’engine/les libs.
  - `main.cpp` — point d’entrée (bootstrap du jeu).
  - `RtypeGame.hpp/.cpp` (exemple) — logique haut-niveau du jeu.
  - `assets/` — images, sons, etc.
  - `README.md` — instructions locales de build/run.

Chaque jeu consomme:
- Le moteur ECS (`Ecs.hpp`, Engine/World, Components, Systems).
- La couche graphique (`GraphicsEngine`, SFML) via `Texture`, `Renderable`, etc.
- La gestion des entrées (`InputManager`).

---

## 2) Intégration au moteur ECS

Un jeu configure ses composants, enregistre ses systèmes, puis exécute la boucle via l’`Engine`.

Étapes typiques:
1. Créer un `ecs::Engine` et un `ecs::World`.
2. Enregistrer les composants utilisés (Transform, Motion, Player, Enemy, Texture, Renderable, etc.).
3. Ajouter les systèmes nécessaires (Input, Mouvement, Tir, Collisions, Rendu, Caméra, HUD…).
4. Instancier les entités (player, ennemis, parallax/background, UI).
5. Lancer `engine.run(world)`.

Exemples de composants courants:
- Gameplay: `Player`, `Enemy`, `Gun`, `EnemyGun`, `Bullet`, `MovementPattern`.
- Rendu: `Texture`, `Renderable`, `Animation`, `RectRenderable`, `Camera`.
- Physique: `Transform`, `Motion`.
- Ressources (context): `GameState`, `PlayerState`, `AudioResources`.

---

## 3) Exemple: jeu R-Type offline

Le jeu de démonstration `rtype` illustre la mise en place complète.

- Dossier: `src/Games/rtype/`
- Point d’entrée: `main.cpp`
- Lancement de la logique: `start_game()` (défini dans `RtypeGame.cpp`).
- Rendu: sprites SFML + rectangles (HUD/Hitbox), animations par frames.
- Inputs: flèches pour bouger, espace pour tirer, `I` pour invincibilité.

### Build
Depuis la racine du dépôt:
```bash
cmake --build build --target rtype_ecs_offline
```

### Run
```bash
./build/src/Games/rtype/rtype_ecs_offline
```

### Points notables
- Spawning progressif via `EnemySpawnerSystem` et configuration `LEVELS`.
- Différents patterns de tir (ennemis/boss).
- `HUDUpdateSystem` pour ancrer la barre de vie à la caméra.
- Parallax du fond (`ParallaxSystem`) avec wrap fluide.

---

## 4) Ajouter un nouveau jeu

1. Créer un dossier `src/Games/<mon_jeu>/`.
2. Ajouter `CMakeLists.txt` pour une cible exécutable, liant votre jeu contre l’engine et SFML:
   - `add_executable(<target> main.cpp)`
   - `target_link_libraries(<target> PRIVATE rtype_ecs SFML::Graphics SFML::Window SFML::System)`
3. Créer `main.cpp` (point d’entrée) et une fonction de lancement (ex: `start_game()`).
4. Déclarer et implémenter vos composants et systèmes.
5. Optionnel: dossier `assets/` et `README.md` local.

Conseils:
- Regrouper les composants et systèmes spécifiques dans des fichiers dédiés pour la lisibilité.
- Précharger les textures/audio si nécessaire et stocker des pointeurs dans le contexte (`world.ctx()`).
- Trier l’ordre des systèmes (physique → gameplay → collisions → HUD → rendu).

---

## 5) API et exemples d’utilisation

### Démarrage minimal
```cpp
int main() {
    // Bootstrap: créer le monde et lancer start_game()
    // ... votre code d’initialisation
    return 0;
}
```

### Enregistrement de composants
```cpp
// world.register_component<Transform>();
// world.register_component<Motion>();
// world.register_component<Player>();
// ...
```

### Ajout de systèmes
```cpp
// world.add_system<Motion, Player, Animation>(PlayerInputSystem);
// world.add_system<Player, Gun, Transform>(ShootingSystem);
// world.add_system<Transform, Renderable, Texture>(GraphicRegisterSystem());
// ...
```

### Création d’une entité joueur
```cpp
// ecs::entity player = world.registry.spawn_entity();
// world.registry.emplace_component<Transform>(player, Transform{120.f, 300.f, 0.f, 1.f});
// world.registry.emplace_component<Player>(player, Player{0});
// world.registry.emplace_component<Gun>(player, Gun{0.f, 0.25f});
// world.registry.emplace_component<Renderable>(player, Renderable{true});
// world.registry.emplace_component<Texture>(player, /* config texture */);
```

---

## 6) Bonnes pratiques
- Utiliser des `z_index` cohérents pour le tri des couches (fond < gameplay < UI).
- Encapsuler l’audio (sons, musique) dans une ressource (`AudioResources`).
- Limiter le nombre d’ennemis actifs pour garder des performances stables.
- Utiliser des `RectRenderable` transparents pour les hitbox (debug) et les collisions AABB.
- Centraliser les constantes (taille monde, vitesses, quotas) dans un seul fichier.

---

## 7) Débogage et extensions
- Activer des logs de progression (spawns, kills, intermissions, boss).
- Ajouter des systèmes de texte HUD (police fallback via `loadFallbackFont`).
- Étendre les patterns de mouvement/tir en composants modulaires.
- Factoriser des systèmes communs dans l’engine si réutilisés par plusieurs jeux.

---

## 8) Références utiles
- `src/Games/blueprint.md` — aperçu structurel.
- `src/Games/rtype/README.md` — guide local pour R-Type offline.
- `src/Games/rtype/RtypeGame.cpp` — implémentation détaillée des systèmes et entités.
