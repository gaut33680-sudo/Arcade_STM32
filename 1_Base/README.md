# Arcade : Pong + Space Invaders + Pacman sur STM32H747I-DISCO

Portage C++ du projet Java `Arcade 3` : les trois jeux dans un seul firmware, choisis depuis un menu.
L'architecture orientée objet du Java est conservée : modèle-vue-contrôleur, patron Observateur,
Fabrique et classes communes aux trois jeux.

| Menu | Pong | Space Invaders | Pacman |
|---|---|---|---|
| ![](Docs/capture_menu.png) | ![](Docs/capture_pong.png) | ![](Docs/capture_space_invaders.png) | ![](Docs/capture_pacman.png) |

## Flasher la carte

Dans STM32CubeProgrammer, clique sur *Connect*, puis dans *Erasing & Programming* choisis `Binaries/Arcade.hex`
et lance *Start Programming*. Termine par *Disconnect*, puis appuie sur RESET.

## Commandes

| Java (fenêtre Swing) | Carte |
|---|---|
| Liste déroulante + bouton Play | Menu : joystick haut/bas, puis **SEL** ou **WAKEUP** |
| Flèches / ZQSD | Joystick |
| ESPACE (tir, Space Invaders) | **WAKEUP** (maintenu = tir répété, 300 ms minimum entre deux tirs) |
| P / bouton Pause | Appui **court** sur SEL (appui central du joystick) |
| Entrée (rejouer en fin de partie) | SEL ou WAKEUP |
| Changer de jeu dans la liste | Appui **long** (1,5 s) sur SEL → retour au menu |

## Diagramme de classes

![](Docs/diagramme_classes.png)

Fichiers : `Docs/diagramme_classes.png` / `.svg` (image) et `Docs/diagramme_classes.puml` (source PlantUML,
modifiable et affichable dans IntelliJ, VS Code ou sur plantuml.com). Ils sont produits par `Tools/class_diagram.py`.

### Classes communes

| Classe | Rôle | Utilisée par |
|---|---|---|
| `Observable` / `Observer` | patron Observateur (la vue observe le modèle) | tout le projet |
| `Entity` | entité dessinable : position, image, collisions | les 3 jeux |
| `Sprite` | lutin horizontal piloté au joystick | Pong (raquette), Space Invaders (vaisseau) |
| `GridEntity` (abstraite) | entité qui se déplace case par case | Pacman (`Pacman`, `Ghost`) |
| `Game` (abstraite) | état, score, vies, pause, boucle de jeu, abonnement de la vue | `Pong`, `Spaceinvaders`, `PacmanGame` |
| `Enemies<T, N>` (abstraite, générique) | bloc d'ennemis animé périodiquement | `Invaders`, `Ghosts` |
| `GameFactory` + `TypeGame` | patron Fabrique : le contrôleur ne connaît que `Game` | `Controller` |
| `View`, `Controller` | vue (menu + jeu) et contrôleur communs aux 3 jeux | `Arcade` |
| `FixedList<T, N>`, `Pool<T, N>` | remplacent `ArrayList` et `new` sans allocation dynamique | `Game`, `Enemies`, `Spaceinvaders` |

Chaque jeu ne contient que ses règles : `tick()`, ses commandes et son décor (`paintBackground`).

## Ce qui change par rapport au Java

| Java | C++ embarqué |
|---|---|
| Un thread par boucle de jeu, bloc d'ennemis, missile | `Game::step()` et `onStep()`, appelées par la boucle principale (`Arcade`) au même rythme |
| `synchronized (lock)`, `volatile` | supprimés : tout s'exécute l'un après l'autre |
| `new Pong()` dans la fabrique | *placement new* dans un emplacement mémoire unique, de la taille du plus gros jeu |
| `ArrayList`, `CopyOnWriteArrayList`, `new Bullet()` | `FixedList`, copie de la liste avant suppression, `Pool` de 16 missiles |
| `instanceof` dans la vue | `Observable::kind()` (pas de RTTI) |
| `ImageIcon`, `Images.tile()` | images converties une fois pour toutes en tableaux ARGB (`Tools/make_images.py`) |
| `Math.random()`, `Random` | `Random` (xorshift32, singleton) |

**Pacman :** les cases passent de 24 à 20 px, sinon le labyrinthe (504 px de haut) ne tiendrait pas dans les 480 px de l'écran.
Les périodes passent de 30 à 36 ms pour Pacman et de 40 à 48 ms pour les fantômes : la vitesse en cases par seconde est la même qu'en Java.

## Compiler / tester

```bash
make                                # firmware -> Binaries/Arcade.hex
make tests                          # 31 vérifications sur PC (menu + 3 jeux)
make flash                          # programme la carte (STM32CubeProgrammer CLI)
make vscode                         # compile_commands.json pour l'arbre des classes dans VS Code
python3 Tools/class_diagram.py Docs # régénère le diagramme de classes
```

Le firmware compile sans avertissement (59 Ko de Flash, 4 Ko de RAM, aucune allocation dynamique).
**Il n'a pas encore été essayé sur la carte.** Si une direction du joystick est inversée, change `JOYSTICK_SWAP_LR` ou `JOYSTICK_SWAP_UD`
dans `Game/Inc/Config.hpp`.
