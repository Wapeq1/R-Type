# Choix des technologies graphiques pour le lobby et le moteur de jeu

* Status: accepted
* Deciders: Raphael Maigret, Enzo Luis
* Date: 2025-12-04

Technical Story: Choisir deux technologies graphiques adaptées pour séparer proprement l’interface (lobby) et le moteur de jeu.

## Context and Problem Statement

Le projet R-Type nécessite deux environnements distincts :  
1) un lobby complexe avec gestion UI, listes de joueurs et interactions,  
2) un jeu 2D temps réel nécessitant un rendu rapide et une API simple.  

La question : **Quelles technologies adopter pour optimiser le développement, la stabilité et la performance des deux parties ?**

## Decision Drivers

* Besoin d’une UI robuste et productive pour le lobby
* Besoin d’un moteur 2D simple, performant et flexible pour le gameplay
* Limiter la complexité du pipeline graphique
* Assurer une bonne portabilité et une intégration C++
* Séparer proprément l’interface et le moteur

## Considered Options

* Option 1 : Lobby en Qt, jeu en SFML  
* Option 2 : Lobby en SDL2 (custom UI), jeu en SDL2  
* Option 3 : Lobby en ImGui, jeu en SFML  
* Option 4 : Lobby et jeu en Raylib
* Option 5 : Lobby et jeu en SFML (full SFML)

## Decision Outcome

Chosen option: **"Lobby en Qt + Jeu en SFML"**, because c’est l’option la plus équilibrée : Qt est idéal pour une interface riche et structurée, tandis que SFML est très adapté au rendu 2D simple et au moteur maison du jeu.

### Positive Consequences

* Productivité élevée pour le lobby grâce aux outils Qt  
* Rendu 2D simple et efficace pour le moteur avec SFML  
* Séparation claire entre interface utilisateur et gameplay  
* Intégration naturelle avec le code C++ existant du projet

### Negative Consequences

* Deux technologies à maintenir  
* Qt apporte de la lourdeur dans le projet (Difficulté à build)
* SFML est moins flexible que SDL2 pour certains besoins bas niveau

## Pros and Cons of the Options

### Option 1 — Qt (lobby) + SFML (jeu)

* Good, because Qt fournit une UI complète, stable et professionnelle  
* Good, because SFML simplifie fortement le développement du moteur 2D  
* Good, because séparation claire UI / gameplay  
* Bad, because Qt est lourd et impose des outils spécifiques  
* Bad, because SFML a un écosystème limité

### Option 2 — SDL2 partout

* Good, because un seul framework pour tout  
* Good, because très portable et flexible  
* Bad, because UI du lobby entièrement à coder à la main  
* Bad, because productivité faible pour créer des écrans complexes

### Option 3 — ImGui (lobby) + SFML (jeu)

* Good, because ImGui est ultra léger et simple  
* Good, because SFML s’intègre bien avec ImGui  
* Bad, because ImGui n’est pas adapté pour un lobby “joueur” esthétique  
* Bad, because UI difficile à personnaliser correctement

### Option 4 — Raylib pour tout

* Good, because API fun et simple  
* Good, because multi-langages et pédagogique  
* Bad, because pas adapté à un lobby avancé  
* Bad, because moins structuré pour un grand projet réseau comme R-Type

### Option 5 — Full SFML (lobby + jeu)

* Good, because un seul framework à maîtriser  
* Good, because intégration parfaite entre lobby et moteur  
* Good, because API simple et homogène  
* Bad, because SFML n’a aucune vraie UI avancée  
* Bad, because tout doit être codé “à la main” (boutons, champs texte, scroll, focus…)  
* Bad, because maintenance et polish du lobby beaucoup plus coûteux

## Links

* Aucun pour le moment
