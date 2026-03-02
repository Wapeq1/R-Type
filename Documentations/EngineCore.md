# Documentation détaillée de engine_core (Engine)

Ce document décrit l’architecture et l’usage du dossier src/Engine/engine_core, en détaillant chaque sous-dossier, les concepts clés, ainsi que des exemples pratiques pour démarrer.

- Public visé: développeurs de jeux utilisant ce moteur
- Architecture: Entity–Component–System (ECS)
- Référence associée: voir aussi src/Engine/engine_core/ECS/ECS_Engine_Documentation.md

Sommaire
- 1. Vue d’ensemble
- 2. Concepts ECS essentiels
- 3. Arborescence et rôles des sous-dossiers
  - 3.1 ECS/
  - 3.2 Components/
  - 3.3 Systems/
  - 3.4 RegistryLogic/ + Ecs.hpp/.cpp
  - 3.5 World.hpp/.cpp
  - 3.6 EventBus/
  - 3.7 InputsHandler/
  - 3.8 Resources/
- 4. Exemples pratiques
- 5. Ordonnancement des systèmes et bonnes pratiques
- 6. Réseau et synchronisation (aperçu)
- 7. Dépannage rapide

1. Vue d’ensemble
- engine_core fournit le cœur de l’exécution ECS: entités, composants (données), systèmes (logique), boucle d’update par monde, événements, entrées et gestion de ressources.
- La logique de jeu se code en composants (structs de données) et systèmes (fonctions pures exécutées à chaque frame sur un sous-ensemble d’entités).
- Le moteur offre des composants et systèmes natifs pour accélérer le prototypage (Transform, Velocity, Renderable, etc.).

2. Concepts ECS essentiels
- Entité: identifiant léger (pas de logique, pas de vtable). Créées/détruites par la Registry.
- Composant: structure de données, sérialisable si nécessaire (réseau). Pas de logique métier.
- Système: fonction appelée par World.update(); reçoit Registry et des vues (sparse_array) de composants ciblés, itère sur les entités qui possèdent les composants requis.
- Monde (World): regroupe Registry + liste ordonnée de systèmes + configuration; c’est l’unité d’exécution (client, serveur, offline, etc.).

3. Arborescence et rôles des sous-dossiers

3.1 ECS/
- Contenu: primitives ECS (vues/sparse arrays, utilitaires d’itération), définitions génériques pour brancher des systèmes.
- Référence détaillée: src/Engine/engine_core/ECS/ECS_Engine_Documentation.md
- But: fournir les abstractions pour enregistrer des composants, créer des systèmes et exécuter des passes.

Usage type
```cpp
// Enregistrement d’un composant et d’un système
world.register_component<Transform>();
world.register_component<Velocity>();

world.add_system<Transform, Velocity>(movement_system);

// Mise à jour à chaque frame
world.update();
```

3.2 Components/
- Contient les composants « natifs » fournis par le moteur.
- Exemples de fichiers: Transform.hpp, Velocity.hpp, Motion.hpp, Collider.hpp, Lifetime.hpp, Renderable.hpp, Texture.hpp, TextUI.hpp, Camera.hpp, Input.hpp, Player.hpp, PhysicsBody.hpp, Tags.hpp, NetworkReplicated.hpp.
- Intentions d’usage (exemples):
  - Transform: position/orientation/échelle d’une entité.
  - Velocity/Motion: vitesse/accélération.
  - Renderable/Texture/TextUI/Camera: rendu 2D/texte/caméra.
  - Collider/PhysicsBody: collisions/physique.
  - Player/Tags: marquage d’entités (joueur, ennemi, bullet, etc.).
  - Lifetime: durée de vie limitée (bullets, effets).
  - Input: état d’entrée côté client.
  - NetworkReplicated: identifiants et masques de réplication réseau.

Exemple d’attachement
```cpp
entity e = world.registry.spawn_entity();
world.registry.emplace_component<Transform>(e, /* params du ctor */);
world.registry.emplace_component<Velocity>(e, /* params du ctor */);
```

3.3 Systems/
- Contient les systèmes « natifs ». Ils itèrent sur des ensembles de composants pour appliquer des règles (mouvement, collisions, durée de vie, rendu, etc.).
- Signature type d’un système:
```cpp
void system(Registry& reg, sparse_array<CompA>& a, sparse_array<CompB>& b /*, ...*/);
```
- Exemple d’idée de systèmes communs:
  - MovementSystem: applique Velocity sur Transform.
  - CollisionSystem: détecte collisions via Collider/PhysicsBody.
  - LifetimeSystem: décrémente et détruit les entités expirées.
  - RenderSystem: lit Transform/Renderable/Texture/Camera et dessine.

3.4 RegistryLogic/ + Ecs.hpp/.cpp
- Rôle: implémentation de la Registry (création/destruction d’entités, associaton/lecture/suppression de composants, vues).
- Opérations typiques:
  - spawn_entity(), destroy_entity(entity)
  - emplace_component<T>(entity, args...), remove_component<T>(entity)
  - get_component<T>(entity), has_component<T>(entity)
  - vues/sparse_array<T> pour itérer efficacement sur les entités qui possèdent T.

Exemple
```cpp
entity e = world.registry.spawn_entity();
world.registry.emplace_component<Transform>(e, 0.f, 0.f);
if (world.registry.has_component<Transform>(e)) {
  auto& t = *world.registry.get_component<Transform>(e);
  // ...
}
```

3.5 World.hpp/.cpp
- Le World orchestre l’ordre des systèmes et expose une API simple:
  - register_component<T>()
  - add_system<Comps...>(fn)
  - update() pour exécuter les systèmes
  - accès à la Registry via world.registry

Exemple de setup minimal
```cpp
World world;
world.register_component<Transform>();
world.register_component<Velocity>();
world.add_system<Transform, Velocity>(movement_system);

auto player = world.registry.spawn_entity();
world.registry.emplace_component<Transform>(player, /* ... */);
world.registry.emplace_component<Velocity>(player, /* ... */);

for (;;) {
  world.update();
}
```

3.6 EventBus/
- Fournit un bus d’événements pour dé-corréler les systèmes (publish/subscribe).
- Avantages: réduire les dépendances fortes et faciliter le test unitaire.

Exemple (schéma)
```cpp
struct ShootEvent { entity shooter; };

// Emission dans un système Input/Tir
bus.publish(ShootEvent{ player });

// Abonnement dans un système Spawner
bus.subscribe<ShootEvent>([&](const ShootEvent& ev){
  // créer une bullet, etc.
});
```

3.7 InputsHandler/
- Centralise la collecte des entrées (clavier/manette) côté client.
- Fournit un composant Input et/ou un service pour mapper les actions (MoveLeft, Fire, Pause, ...).

Exemple d’usage dans un système
```cpp
void input_system(Registry& reg, sparse_array<Input>& inputs /*, ...*/) {
  // Lire l’état d’Input et produire des événements ou modifier Velocity
}
```

3.8 Resources/
- Gestion des ressources (textures, polices, …) et leur cycle de vie.
- Objectifs: chargement paresseux, centralisation, partage entre entités.

Exemple schématique
```cpp
auto tex = resources.textures.load("assets/player.png");
world.registry.emplace_component<Texture>(e, tex);
world.registry.emplace_component<Renderable>(e, /* z-order, etc. */);
```

4. Exemples pratiques

4.1 Définir un système de mouvement
```cpp
void movement_system(Registry& reg,
                     sparse_array<Transform>& t,
                     sparse_array<Velocity>& v) {
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] && v[i]) {
      t[i]->x += v[i]->vx;
      t[i]->y += v[i]->vy;
    }
  }
}
```

4.2 Installer un monde « client » minimal
```cpp
World world;
world.register_component<Transform>();
world.register_component<Velocity>();
world.register_component<Renderable>();
world.register_component<Texture>();
world.register_component<Input>();

world.add_system<Input>(input_system);
world.add_system<Transform, Velocity>(movement_system);
world.add_system<Transform, Texture, Renderable>(render_system);

auto player = world.registry.spawn_entity();
world.registry.emplace_component<Transform>(player, /* ... */);
world.registry.emplace_component<Velocity>(player, /* ... */);
world.registry.emplace_component<Texture>(player, /* handle */);
world.registry.emplace_component<Renderable>(player, /* ... */);

for (;;) { world.update(); }
```

4.3 Installer un monde « serveur » minimal
```cpp
World world;
world.register_component<Transform>();
world.register_component<Velocity>();
world.register_component<Collider>();
world.register_component<Lifetime>();

world.add_system<Transform, Velocity>(movement_system);
world.add_system<Transform, Collider>(collision_system);
world.add_system<Lifetime>(lifetime_system);

for (;;) { world.update(); }
```

5. Ordonnancement des systèmes et bonnes pratiques
- Conservez un ordre stable des systèmes (ex.: Input → Movement → Physics/Collision → GameLogic → Lifetime → Replication → Interpolation/Render côté client).
- Composants = données seulement. Pas de logique, pas d’allocations coûteuses dans les constructeurs.
- Systèmes = fonctions pures, déterministes, sans effets de bord globaux.
- Favorisez des petites structures de composants pour de bons cache hits.
- Utilisez EventBus pour découpler; évitez les dépendances en cascade entre systèmes.

6. Réseau et synchronisation (aperçu)
- Le composant NetworkReplicated marque les entités à synchroniser.
- Côté serveur: un système de réplication produit des snapshots vers les clients.
- Côté client: prédiction, réconciliation et interpolation pour un rendu fluide.
- Détails: voir la section 7 de src/Engine/engine_core/ECS/ECS_Engine_Documentation.md

Exemple d’attachement réseau
```cpp
world.registry.emplace_component<NetworkReplicated>(
  player, /* net_id */ 42, /* mask */ REPL_TRANSFORM, /* owned_by_client */ true
);
```

7. Dépannage rapide
- Symptômes: rien ne bouge → vérifier l’enregistrement des composants + add_system + world.update()
- Crash sur accès composant → vérifier has_component() avant get_component(); garder les index synchronisés dans les systèmes.
- Artéfacts visuels → vérifier Transform/Camera et l’ordre Render après Interpolation.
- Désync réseau → vérifier masques de réplication et sérialisation des composants concernés.

Références complémentaires
- ECS détaillé: src/Engine/engine_core/ECS/ECS_Engine_Documentation.md
- Exemples de jeu: Documentations/GamesQuickstart.md
