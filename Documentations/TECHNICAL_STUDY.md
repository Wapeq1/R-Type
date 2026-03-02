# Étude Technique - R-Type

Ce document présente les choix techniques, les algorithmes et les design patterns utilisés dans le cadre du projet R-Type. L'objectif est de justifier l'architecture logicielle adoptée pour répondre aux contraintes de performance, de maintenabilité et de scalabilité inhérentes à un jeu multijoueur en temps réel.

## 1. Architecture Globale

Le projet suit une architecture **Client-Serveur** classique pour les jeux multijoueurs, mais intègre une architecture **ECS (Entity Component System)** pour la gestion logique du jeu, tant côté client que serveur.

### Patterns Principaux
- **ECS (Entity Component System)** : Cœur du moteur de jeu.
- **Singleton** : Gestionnaire de logs.
- **Observer / EventBus** : Communication découplée entre les systèmes.
- **Reactor / Proactor (via Asio)** : Gestion réseau asynchrone.

---

## 2. Le Moteur de Jeu (ECS)

### Justification
L'utilisation d'un ECS a été privilégiée par rapport à une approche orientée objet classique (héritage) pour plusieurs raisons :
1. **Performance (Data-Oriented Design)** : Les composants sont stockés de manière contiguë en mémoire (via des `Sparse Arrays`), ce qui améliore la localité du cache CPU et réduit les cache misses.
2. **Modularité** : Les entités sont définies par composition de données (Composants) plutôt que par hiérarchie de classes. Cela permet de créer de nouveaux types d'ennemis ou d'objets sans modifier la structure du code.
3. **Séparation des préoccupations** : La logique (Systèmes) est totalement séparée des données (Composants).

### Implémentation (`src/Engine/engine_core/ECS`)
- **World** : Conteneur principal qui gère le `Registry` et les ressources globales.
- **Registry** : Gestionnaire central des entités et des composants. Il utilise probablement des `Sparse Sets` pour mapper les IDs d'entités aux index des composants, offrant un accès en O(1).
- **Systems** : Fonctions ou classes qui itèrent sur les entités possédant une signature de composants spécifique (ex: `Transform` + `Velocity`).

---

## 3. Module Réseau (`src/Tools/Network`)

Le réseau est un composant critique nécessitant une faible latence et une haute fiabilité selon le contexte.

### Bibliothèque : Asio (Standalone / Boost)
Nous utilisons **Asio** pour la gestion des entrées/sorties. Ce choix se justifie par son modèle asynchrone robuste (Proactor pattern), permettant au serveur de gérer de multiples connexions simultanées sans bloquer le thread principal.

### Protocoles : TCP vs UDP
L'architecture réseau est hybride :

1. **TCP (Transmission Control Protocol)** :
    - **Usage** : Lobby, Chat, Gestion des salles, Connexion/Déconnexion.
    - **Justification** : Ces opérations nécessitent une fiabilité absolue (garantie de l'ordre et de la livraison). La latence est moins critique ici.
    - **Implémentation** : `ClientSession` gère la socket TCP et utilise `enable_shared_from_this` pour maintenir la session en vie tant que des opérations asynchrones sont en cours.

2. **UDP (User Datagram Protocol)** :
    - **Usage** : Gameplay (Positions, Tirs, États du jeu).
    - **Justification** : Le gameplay temps réel exige une latence minimale. La perte de quelques paquets de position est acceptable car ils seront rapidement remplacés par les suivants (interpolation côté client).
    - **Implémentation** : Le serveur écoute sur un port UDP unique et dispatch les messages en fonction de l'endpoint de l'expéditeur.

### Sérialisation et Compression (`Serializer`)
Pour optimiser la bande passante :
- **Sérialisation Binaire** : Les données sont converties en flux d'octets (`std::vector<uint8_t>`) plutôt qu'en texte (JSON/XML) pour le gameplay, réduisant drastiquement la taille des paquets.
- **Compression RLE (Run-Length Encoding)** : Implémentée dans `Serializer.cpp`. Cet algorithme simple compresse les séquences de données répétitives (ex: une map avec beaucoup de vide). Il est léger en CPU, ce qui est crucial pour le temps réel.
- **Intégrité (CRC32)** : Chaque message inclut un checksum CRC32 pour valider que les données n'ont pas été corrompues durant le transport.

---

## 4. Le Logger (`src/Tools/Log`)

### Design Pattern : Singleton
La classe `Logger` utilise le pattern **Singleton** (`Logger::instance()`).

**Justification** :
- **Accès Global** : Le système de log doit être accessible depuis n'importe quel endroit du code (Réseau, ECS, Core) sans avoir à passer une instance en paramètre partout.
- **Ressource Unique** : Il empêche les conflits d'accès concurrents au fichier de log (une seule instance écrit dans le fichier).

### Fonctionnalités
- **Variadic Templates** : La méthode `log` utilise des templates variadiques pour permettre un formatage de chaîne flexible et performant (type-safe) sans le coût du parsing de `printf` au runtime.
- **Niveaux de Log** : Filtrage dynamique des messages (Debug, Info, Error) pour ajuster la verbosité sans recompiler.

---

## 5. Gestion des Événements (`EventBus`)

### Design Pattern : Observer / Pub-Sub
Le système `EventBus` permet aux différents systèmes de l'ECS de communiquer sans dépendance directe.

**Justification** :
- Découplage fort : Le système de collision peut émettre un événement `CollisionEvent` sans savoir que le système de son (`AudioSystem`) et le système de particules (`ParticleSystem`) l'écoutent.
- Facilite l'ajout de nouvelles fonctionnalités (ex: ajouter un système de succès qui écoute les événements de mort d'ennemis).

---

## 6. Lobby Server (`src/Tools/Network/Lobby`)

Le serveur de Lobby gère la méta-partie du jeu.

- **Protocole JSON** : Contrairement au gameplay, les échanges du lobby utilisent JSON (`nlohmann::json`). Bien que plus verbeux, cela facilite grandement le débogage et l'extension des structures de données complexes (listes de salles, configurations de partie).
- **Gestion des Salles (`Room`)** : Chaque salle est une instance logique isolée regroupant des joueurs. Cela prépare l'architecture au lancement de processus de jeu dédiés ou de threads isolés pour chaque partie.
