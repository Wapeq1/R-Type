# Guide d’utilisation rapide des jeux (src/Games)

Ce complément fournit des exemples synthétiques pour utiliser et étendre les jeux.

## Construire un jeu existant
```bash
cmake --build build --target rtype_ecs_offline
```

## Lancer le jeu
```bash
./build/src/Games/rtype/rtype_ecs_offline
```

## Ajouter une cible CMake (exemple)
```cmake
# CMakeLists.txt dans src/Games/monjeu
cmake_minimum_required(VERSION 3.16)
add_executable(monjeu main.cpp)
target_link_libraries(monjeu PRIVATE rtype_ecs SFML::Graphics SFML::Window SFML::System)
```

## Boucle de démarrage type
```cpp
// main.cpp
int main() {
    // Créez le monde et lancez votre start_game()
    // ...existing code...
    return 0;
}
```

## Checklist composants/systèmes
- Components: Transform, Motion, Player/Enemy, Gun/EnemyGun, Bullet, Texture, Renderable, Animation, Camera, UIElement.
- Systems: Input, Mouvement, Tir, Collisions, Bounds, Spawner, Patterns, Parallax, Animation, HUD, Renderer.

## Conseils
- Commencez par un joueur + fond + tir.
- Ajoutez progressivement spawner + ennemis.
- Gardez l’ordre des systèmes stable et documenté.