# Arcade double cœur : Pong + Space Invaders + Pacman sur STM32H747I-DISCO

Version **multicœur** du projet (voir `../1_Base`) : les deux processeurs de la carte travaillent en même temps.

- **Cortex-M4** (200 MHz) : le **jeu**. Il lit le joystick, fait tourner le contrôleur et le modèle (Pong, Space Invaders, Pacman).
- **Cortex-M7** (400 MHz) : l'**affichage**. Il dessine à l'écran ce que le M4 lui envoie.

Les deux cœurs ne communiquent que par une **Scene** : une « photo » de ce qu'il faut afficher (664 octets). Elle est rangée en mémoire partagée (SRAM4, à l'adresse `0x38000000`) et protégée par le **sémaphore matériel n°1** (HSEM).

Le PDF `Docs/Arcade_multicoeur_resume.pdf` résume tout cela en quelques pages.

## Flasher la carte

Comme pour la version simple : dans STM32CubeProgrammer, *Connect*, puis *Erasing & Programming* avec `Binaries/Arcade.hex`, *Start Programming*, *Disconnect* et RESET.
Le fichier `.hex` contient les deux programmes : le M7 à `0x08000000` et le M4 à `0x08100000`.

**Les LED** indiquent l'état des deux cœurs :

| LED | Signification |
|---|---|
| verte allumée | le M7 a démarré |
| bleue qui clignote (1 fois par seconde) | le M4 fait tourner le jeu |
| rouge allumée | le M4 ne s'est pas réveillé, ou l'écran n'a pas été détecté |

Si l'écran reste sur « Démarrage du Cortex-M4... », c'est que le M7 n'a reçu aucune Scene du M4.

## Qui fait quoi

| Fichiers | Cœur |
|---|---|
| `Game`, `Pong`, `Spaceinvaders`, `Invaders`, `PacmanGame`, `Maze`, `Entity`, `GridEntity`, `Random`, `Controller`, `GameFactory` | **M4**, sans changement de comportement |
| `View` : l'observateur, qui fabrique la Scene (`publish()`) au lieu de dessiner | **M4** |
| `ArcadeM4`, `MainM4`, `Platform_cm4.cpp` (joystick, WAKEUP, LED bleue) | **M4** |
| `Renderer` : l'ancien dessin de `View`, qui lit maintenant la Scene ; `Canvas`, `Font` | **M7** |
| `ArcadeM7`, `MainM7`, `Platform_cm7.cpp` (écran, double tampon) | **M7** |
| `Scene.hpp`, `Ipc.hpp` + `Ipc_stm32.cpp` (verrou HSEM), `ImageTable`, `Images` | **les deux** |

Les listes exactes se trouvent dans `Firmware/Makefile` (`GAME_CM4`, `GAME_CM7`, `GAME_COMMON`).

## Les points délicats du multicœur, et leur solution

| Problème | Solution dans le code |
|---|---|
| Les deux cœurs lisent et écrivent la Scene en même temps | Verrou : sémaphore matériel n°1 (`ipc::lock()` / `unlock()`), gardé seulement le temps d'une copie |
| Le cache de données du M7 pourrait garder une vieille copie de la Scene | Région 2 du MPU : la SRAM4 est déclarée **non cacheable** (`main.c`) |
| Le processeur peut réordonner les accès à la mémoire | Barrières `__DMB()` après la prise du verrou et avant sa libération |
| Les deux programmes doivent placer la Scene à la même adresse | Section `.shared` à `0x38000000` dans les deux scripts `.ld`, vérifiée par `ASSERT` |
| Les deux programmes doivent voir la même structure | Même fichier `Scene.hpp` + `static_assert` sur la taille |
| Un pointeur vers une image n'a pas de sens pour l'autre cœur | Les images sont désignées par un numéro (`ImageTable`) |
| Configurer un port GPIO depuis les deux cœurs à la fois peut corrompre ses registres | Le M7 configure toutes les broches **avant** de réveiller le M4 ; le M4 se contente de les lire |
| La mémoire partagée n'est pas initialisée au démarrage | Le M7 la remet à zéro, puis réveille le M4 (sémaphore n°0) |

## Compiler et tester

```bash
make                                # firmware -> Binaries/Arcade.hex (M7 + M4)
make tests                          # 39 vérifications (M4 puis M7 à chaque ms) + 2 vrais threads sous ThreadSanitizer
make race                           # démonstration : sans verrou, ThreadSanitizer détecte la course
make flash                          # programme la carte (STM32CubeProgrammer CLI)
make vscode                         # compile_commands.json pour l'arbre des classes dans VS Code
python3 Tools/class_diagram.py Docs # régénère le diagramme de classes
```

Les deux programmes compilent sans avertissement :

| | Flash | RAM |
|---|---|---|
| M4 (jeu) | 30 Ko | 7 Ko |
| M7 (affichage) | 53 Ko | 3 Ko |
| Mémoire partagée | | 668 octets |

**Cette version n'a pas encore été essayée sur la carte.**

## Diagramme de classes

![](Docs/diagramme_classes.png)
