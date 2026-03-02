# Documentation détaillée du dossier app (Client & Serveur)

Ce document décrit l’architecture des applications Client et Serveur, comment les construire et les utiliser, ainsi que des exemples concrets d’intégration avec le moteur (ECS, événements, entrées, ressources).

- Public visé: développeurs intégrant ou modifiant les applications
- Contexte: projet CMake multi-cibles (Client et Server) s’appuyant sur le moteur et des utilitaires communs
- Références utiles: Documentations/EngineCore.md

Sommaire
- 1. Vue d’ensemble
- 2. Arborescence
  - 2.1 Client/
  - 2.2 Server/
- 3. Build et exécution
- 4. Client: rôles, flux et exemples
- 5. Server: rôles, flux et exemples
- 6. Communication réseau (aperçu)
- 7. Dépannage rapide

1. Vue d’ensemble
- Deux applications distinctes:
  - Client/: collecte des entrées, simulation locale (ECS), rendu, réception des états réseau.
  - Server/: simulation autoritative (ECS), logique de jeu, réplication réseau.
- Les deux s’appuient sur les mêmes concepts ECS (entités, composants, systèmes) décrits dans Documentations/EngineCore.md.

2. Arborescence

2.1 Client/
- Contenu typique:
  - CMakeLists.txt: définition de la cible Client et de ses dépendances.
  - main.cpp: point d’entrée, configuration du monde (World), boucle principale.
  - Core/: orchestration application (ex.: CoreManager, initialisation ECS, chargement ressources).
  - Graphic/: couche d’abstraction graphique (ex.: IGraphic, AGraphic, implémentations).
  - Utils/: utilitaires spécifiques côté client.
  - blueprint.md: notes/blueprint de conception côté client.

2.2 Server/
- Contenu typique:
  - CMakeLists.txt: définition de la cible Server et de ses dépendances.
  - main.cpp: point d’entrée, configuration du monde serveur (systèmes autoritatifs), boucle de ticks.
  - Core/: orchestration serveur (ex.: CoreManager, systèmes réseau, spawners).
  - Utils/: utilitaires côté serveur (logs, timers, config).
  - blueprint.md: notes/blueprint de conception côté serveur.

3. Build et exécution
- Pré-requis: CMake, compilateur C++17+.
- Génération et compilation:
```
mkdir -p build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
- Exécutables:
  - Les binaires sont généralement générés dans build/Client/ et build/Server/ selon la configuration CMake du projet.
  - Exemples:
```
# Lancer le client
./build/Client/<binaire_client>

# Lancer le serveur
./build/Server/<binaire_serveur>
```
  - Les noms exacts de cibles/binaries dépendent des CMakeLists.txt locaux.

4. Client: rôles, flux et exemples

4.1 Rôles
- Collecte des entrées (InputsHandler) et production d’événements (EventBus) côté client.
- Simulation locale: systèmes ECS (Input → Movement → Physics/Collision → GameLogic → Interpolation/Render).
- Rendu via Graphic/ (ex.: AGraphic/IGraphic + implémentation concrète).
- Réception des mises à jour du serveur, interpolation des états.

4.2 Squelette d’un main.cpp (client)
```cpp
int main(int argc, char** argv) {
  // Initialisation application/graphique
  // Création World client (voir Documentations/EngineCore.md)
  World world;
  // Enregistrement composants côté client
  world.register_component<Transform>();
  world.register_component<Velocity>();
  world.register_component<Renderable>();
  world.register_component<Texture>();
  world.register_component<Input>();

  // Déclaration des systèmes dans l’ordre conseillé
  world.add_system<Input>(input_system);
  world.add_system<Transform, Velocity>(movement_system);
  // ... physics/collision, game logic
  world.add_system<Transform, Texture, Renderable>(render_system);

  // Création d’entités
  auto player = world.registry.spawn_entity();
  world.registry.emplace_component<Transform>(player, /* params */);
  world.registry.emplace_component<Velocity>(player, /* params */);
  world.registry.emplace_component<Texture>(player, /* handle */);
  world.registry.emplace_component<Renderable>(player, /* params */);

  // Boucle principale
  while (/* fenêtre ouverte */) {
    world.update();
  }
  return 0;
}
```

4.3 Exemple d’intégration graphique (client)
```cpp
// Pseudo-interface
struct IGraphic {
  virtual ~IGraphic() = default;
  virtual void beginFrame() = 0;
  virtual void drawSprite(/* Transform, Texture, Renderable */) = 0;
  virtual void endFrame() = 0;
};

void render_system(Registry& reg,
                   sparse_array<Transform>& t,
                   sparse_array<Texture>& tex,
                   sparse_array<Renderable>& r) {
  // graphic est une dépendance injectée/contextuelle
  extern IGraphic& graphic;
  graphic.beginFrame();
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] && tex[i] && r[i]) {
      graphic.drawSprite(/* t[i], tex[i], r[i] */);
    }
  }
  graphic.endFrame();
}
```

4.4 Entrées et événements (client)
```cpp
struct ShootEvent { entity shooter; };

void input_system(Registry& reg, sparse_array<Input>& inputs /*, ... */) {
  // Lire l’état d’entrée et publier des événements
  extern EventBus bus;
  for (size_t i = 0; i < inputs.size(); ++i) {
    if (!inputs[i]) continue;
    const auto& in = *inputs[i];
    // ... maj Velocity/Transform
    if (in.firePressed) bus.publish(ShootEvent{ entity{i} });
  }
}
```

5. Server: rôles, flux et exemples

5.1 Rôles
- Simulation autoritative du monde (ECS): mouvements, collisions, logique de jeu, durée de vie, spawn/despawn.
- Réplication des composants pertinents vers les clients (Transform, etc.).
- Gestion des connexions, validation des entrées, réconciliation.

5.2 Squelette d’un main.cpp (serveur)
```cpp
int main(int argc, char** argv) {
  World world; // monde serveur

  // Enregistrer les composants nécessaires
  world.register_component<Transform>();
  world.register_component<Velocity>();
  world.register_component<Collider>();
  world.register_component<Lifetime>();
  // Optionnel: NetworkReplicated pour marquer ce qui part en snapshot
  world.register_component<NetworkReplicated>();

  // Systèmes autoritatifs
  world.add_system<Transform, Velocity>(movement_system);
  world.add_system<Transform, Collider>(collision_system);
  world.add_system<Lifetime>(lifetime_system);
  // world.add_system<...>(replication_system);

  // Boucle de tick fixe (serveur)
  const double dt = 1.0 / 60.0; // 60 FPS serveur
  while (/* server running */) {
    // 1) Recevoir paquets entrants (entrées clients), publier événements
    // 2) world.update() (mouvement, collisions, logique)
    // 3) Produire snapshots et envoyer aux clients
  }
  return 0;
}
```

5.3 Exemple de réplication côté serveur (schéma)
```cpp
void replication_system(Registry& reg,
                        sparse_array<Transform>& t,
                        sparse_array<NetworkReplicated>& net) {
  // Construire un snapshot minimal de Transform pour les entités répliquées
  // et l’envoyer aux clients abonnés
}
```

6. Communication réseau (aperçu)
- Le serveur est source de vérité. Les clients envoient leurs intentions (entrées) et reçoivent des états/snapshots.
- Composant conseillé côté entités répliquées: NetworkReplicated (identifiant réseau, masque des composants, ownership).
- Côté client: prédiction + interpolation (appliquer Transform reçus avec un léger retard pour éviter le jitter).
- Ordonnancement conseillé:
  - Client: Input → Movement → Physics/Collision → GameLogic → Replication-Recv → Interpolation → Render
  - Server: Inputs-Recv → Movement → Physics/Collision → GameLogic → Lifetime → Replication-Send

Exemple d’attachement réseau
```cpp
world.registry.emplace_component<NetworkReplicated>(
  player, /* net_id */ 42, /* mask */ REPL_TRANSFORM, /* owned_by_client */ true
);
```

7. Dépannage rapide
- Le client n’affiche rien:
  - Vérifier que RenderSystem est bien ajouté après l’initialisation graphique.
  - Vérifier les composants Renderable/Texture/Transform attachés aux entités.
- Rien ne bouge:
  - Vérifier l’enregistrement des composants + l’ordre des systèmes + world.update().
- Crash d’accès composant:
  - Toujours tester has_component() avant get_component() et garder les index synchronisés.
- Désynchronisation client/serveur:
  - Vérifier les masques NetworkReplicated, la fréquence de snapshots et la sérialisation des composants.
- Goulots de performance:
  - Favoriser des composants compacts; éviter les allocations dans les systèmes; batcher le rendu côté client.

Références
- Documentations/EngineCore.md (concepts ECS, systèmes, EventBus, Inputs, Ressources)
- blueprint.md dans Client/ et Server/ pour les notes d’implémentation locales
