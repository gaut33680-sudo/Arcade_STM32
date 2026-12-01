# Arcade STM32 : Pong, Space Invaders, Pacman sur STM32H747I-DISCO

**Auteurs :** Gauthier Cazals, Dorian Buet, Willem Chapron — Master 1 ISE, cours « L'approche objet ».

Portage C++ des jeux Java du cours « L'approche objet » sur la carte STM32H747I-DISCO, en **trois versions** :
les mêmes jeux et le même menu, mais trois façons différentes de les faire tourner.

| Dossier | Version | Idée | Cœurs utilisés |
|---|---|---|---|
| `0_Java_Original/` | Java d'origine | le projet du cours sur PC (Swing, threads), avant la conversion en C++ | PC |
| `1_Base/` | de base | une boucle infinie (superboucle) appelle tout à tour de rôle | M7 |
| `2_MultiCoeur/` | multicœur | le M4 fait tourner le jeu, le M7 dessine ; ils partagent une « photo » de l'écran | M4 + M7 |
| `3_FreeRTOS/` | FreeRTOS | une tâche temps réel par thread Java, avec priorités et mutex | M7 |

Le compte rendu `Docs/compte_rendu_architecture.pdf` explique les diagrammes de classes et de séquence et les
choix d'architecture de chaque version.

## Organisation

```
Arcade_STM32_Projet/
├── Makefile              compile / teste les trois versions d'un coup
├── Docs/                 compte rendu (PDF + source LaTeX)
├── Libs/                 pilotes ST (HAL, CMSIS, BSP) et noyau FreeRTOS, communs aux 3 versions
├── 1_Base/
│   ├── Makefile          point d'entrée de la version (make, make tests, make flash...)
│   ├── Game/             les jeux : Inc/ (.hpp) et Src/ (.cpp)
│   ├── Platform/         écran, joystick, temps : STM32H747I-DISCO/ (carte) et Host/ (PC, pour les tests)
│   ├── Firmware/         démarrage de la carte (main.c, startup, linker) + Makefile ARM
│   ├── Tests/            tests sur PC + Makefile
│   ├── Binaries/         Arcade.hex déjà compilé, prêt à flasher
│   ├── Docs/             captures d'écran, diagramme de classes
│   ├── Tools/            scripts Python (police, images, diagrammes)
│   └── README.md         détails de la version
├── 2_MultiCoeur/         même organisation
└── 3_FreeRTOS/           même organisation
```

Chaque version est **indépendante** : ses propres sources, son `Makefile`, ses tests et son `Arcade.hex`.
Seul `Libs/` est partagé, pour ne pas copier trois fois les 20 Mo de pilotes ST.

## Flasher une version (sans rien compiler)

Les fichiers `Binaries/Arcade.hex` sont déjà compilés. Dans **STM32CubeProgrammer** : connecte la carte
(USB ST-LINK), *Connect*, ouvre le `Arcade.hex` de la version voulue, *Start Programming*, puis *Disconnect* et RESET.

Commandes du jeu : joystick pour bouger et choisir, SEL pour lancer / pause / rejouer, appui long sur SEL pour
revenir au menu, bouton WAKEUP pour tirer (Space Invaders).

## Compiler et tester

Le projet a été compilé sur un **Mac à processeur ARM (puce Apple M2)**, avec `arm-none-eabi-gcc` installé par Homebrew.

Prérequis : `make`, la chaîne ARM (`brew install --cask gcc-arm-embedded` sur macOS) et, pour les tests,
le compilateur C++ du système (Xcode Command Line Tools sur macOS).

Depuis ce dossier :

```bash
make              # compile les 3 firmwares -> <version>/Binaries/Arcade.hex
make base         # ou multicoeur, ou rtos : une seule version
make tests        # tests sur PC des 3 versions (~2 min 30)
make clean        # supprime tous les fichiers de compilation
```

Depuis le dossier d'une version (`cd 3_FreeRTOS` par exemple) :

```bash
make              # firmware -> Binaries/Arcade.hex
make tests        # tests sur PC
make flash        # programme la carte (STM32CubeProgrammer CLI)
make vscode       # compile_commands.json : arbre des classes et navigation dans VS Code (clangd)
make help         # liste des commandes
```

État actuel :

| Version | Flash | Compilation | Tests sur PC |
|---|---|---|---|
| `1_Base` | 59 Ko | 0 avertissement | 31 vérifications OK |
| `2_MultiCoeur` | 53 Ko (M7) + 30 Ko (M4) | 0 avertissement | 39 vérifications OK + ThreadSanitizer sans alerte |
| `3_FreeRTOS` | 67 Ko | 0 avertissement | 23 vérifications OK, avec le vrai noyau FreeRTOS |

**Aucune des trois versions n'a encore été essayée sur la carte.** Au démarrage, la LED verte s'allume ;
une LED rouge signale un problème (écran non détecté, Cortex-M4 qui ne démarre pas en multicœur, débordement
de pile d'une tâche en FreeRTOS). Voir le README de chaque version.

## Problèmes fréquents

**`arm-none-eabi-gcc: No such file or directory`** : la chaîne de compilation ARM n'est pas installée.
```bash
brew install --cask gcc-arm-embedded     # demande ton mot de passe Mac
```
Ferme le terminal, ouvre-en un **nouveau**, puis vérifie : `arm-none-eabi-gcc --version`.
Les `Makefile` la trouvent aussi si elle vient de STM32CubeIDE, de STM32CubeCLT ou du `.pkg` d'Arm.
Tu n'en as pas besoin pour flasher : les `Binaries/Arcade.hex` sont déjà compilés.

**`make tests` semble bloqué** : c'est normal pendant quelques dizaines de secondes, les parties jouées
en pilote automatique ne s'affichent pas (environ 20 s pour la base, 1 min pour le multicœur, 50 s pour FreeRTOS).
Si rien ne s'affiche du tout au bout d'une minute, relance sans les « sanitizers » (outils de détection d'erreurs
mémoire, parfois capricieux sur macOS) :
```bash
make clean && make tests SAN=
```
