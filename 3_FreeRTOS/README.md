# Arcade sous FreeRTOS : Pong + Space Invaders + Pacman sur STM32H747I-DISCO

C'est la version **FreeRTOS** du projet (voir `../1_Base`) : les mêmes jeux et le même menu, mais organisés en **tâches** temps réel au lieu d'une boucle unique. FreeRTOS permet de retrouver la structure du projet Java : chaque thread Java redevient une tâche.

| Menu | Pong | Space Invaders | Pacman |
|---|---|---|---|
| ![](Docs/capture_menu.png) | ![](Docs/capture_pong.png) | ![](Docs/capture_space_invaders.png) | ![](Docs/capture_pacman.png) |

## Flasher la carte

Dans STM32CubeProgrammer, choisis `Binaries/Arcade.hex`, puis *Start Programming*, *Disconnect* et RESET. Les commandes sont les mêmes qu'avant (joystick, SEL, WAKEUP).

Si la **LED rouge** s'allume et que tout se fige, une tâche a débordé de sa pile.

## Du Java à FreeRTOS

| Java | FreeRTOS (dans ce projet) |
|---|---|
| `class Game implements Runnable` | `class Game : public Observable, private Task` |
| `public void run() { while (...) }` | `void run() override { for (;;) }` |
| `new Thread(this).start()` | `startTask("jeu", priorité)` → `xTaskCreateStatic` |
| `Thread.sleep(period)` | `sleepUntil(reveil, period)` → `vTaskDelayUntil` (pas de dérive) |
| `synchronized (lock) { ... }` | `{ Synchronized lock; ... }` → mutex FreeRTOS, avec héritage de priorité |
| `alive = false` (le thread se termine) | `stopTask()` → `vTaskDelete` |
| `KeyListener` | tâche « joystick » |
| `repaint()` | tâche « dessin » |

La classe `Task` (`Game/Inc/Task.hpp`) joue le rôle de `java.lang.Thread` : on en hérite, on écrit sa boucle dans `run()`, et `startTask()` la lance. La pile et le descripteur de la tâche sont **dans l'objet** : aucune allocation dynamique, pas même pour FreeRTOS.

## Les tâches

| Tâche | Priorité | Période | Créée par | Rôle |
|---|---|---|---|---|
| joystick | 3 | 33 ms | `Arcade` (toujours là) | lit le joystick, appelle le contrôleur |
| jeu | 2 | 10 / 15 / 36 ms | `Game::start()` | boucle du jeu : écran READY, puis `tick()` |
| ennemis | 2 | `period()` | `Enemies::start()` | bloc d'envahisseurs (qui accélère) ou fantômes |
| missiles | 2 | 10 ms | `Spaceinvaders::start()` | fait avancer tous les missiles |
| dessin | 1 | 16 ms | `Arcade` (toujours là) | photo de la vue, puis dessin |
| IDLE | 0 | — | FreeRTOS | quand rien d'autre n'est prêt |

**Les tâches d'une partie** naissent avec la partie et disparaissent avec elle. Au menu, il y a 3 tâches (joystick, dessin, IDLE). Une partie en ajoute 1 (Pong), 2 (Pacman) ou 3 (Space Invaders). Elles sont supprimées au retour au menu (`Controller::stopCurrent()` → `game->stop()`).

**Pourquoi ces priorités ?**
- **Le joystick passe devant tout le reste**, pour que le jeu réagisse immédiatement.
- **Le dessin passe en dernier.** S'il prend du retard, on saute une image, mais le jeu ne ralentit pas.

**Le verrou du modèle** (`ModelLock`) protège le jeu, la vue et le contrôleur. Chaque tâche le prend avant d'y toucher, exactement comme le `synchronized (game.getLock())` du Java.

La tâche de dessin ne le garde que le temps de prendre une **photo** de la vue (`View::publish()` remplit une `Scene` de 664 octets). Elle dessine ensuite cette photo **sans le verrou** (`Renderer`). Le dessin est long, mais il ne bloque jamais les tâches du jeu.

**En Java, chaque missile était un thread.** Ici, une seule tâche fait avancer tous les missiles. Seize tâches de 3 Ko de pile pour des objets de 3 × 17 pixels gaspilleraient la RAM, et le résultat à l'écran est le même.

## Côté carte

- **Noyau :** FreeRTOS V11.1.0, port `GCC/ARM_CM4F`, celui qu'utilisent les exemples FreeRTOS de ST pour le Cortex-M7 du STM32H7.
- **Configuration :** `Firmware/Core/Inc/FreeRTOSConfig.h`. Tick à 1 ms, préemption, allocation 100 % statique, détection des débordements de pile.
- **`SysTick` est partagé** entre la HAL (`HAL_GetTick`, `HAL_Delay`) et FreeRTOS (`stm32h7xx_it.c`).
- **`SVC_Handler` et `PendSV_Handler`** sont fournis par FreeRTOS (changements de tâche).
- **En attendant le changement d'image de l'écran,** la tâche de dessin s'endort (`vTaskDelay`) au lieu de tourner en rond.
- **Le Cortex-M4 n'est pas utilisé.**

## Compiler et tester

```bash
make                                # firmware -> Binaries/Arcade.hex
make tests                          # tests sur PC avec le VRAI FreeRTOS (≈ 50 s)
make flash                          # programme la carte (STM32CubeProgrammer CLI)
make vscode                         # compile_commands.json pour l'arbre des classes dans VS Code
python3 Tools/class_diagram.py Docs                          # diagramme de classes
```

**Les tests sur PC** utilisent le port POSIX de FreeRTOS : les mêmes tâches, les mêmes priorités et le même verrou que sur la carte, en temps réel. Ils vérifient :
- le menu et les trois jeux (pilote automatique) ;
- la pause : la balle ne bouge plus ;
- le nombre de tâches à chaque étape : elles sont bien créées au lancement d'une partie et supprimées au retour au menu.

Le firmware compile sans avertissement : 67 Ko de Flash, 22 Ko de RAM (surtout les piles des tâches).

**Il n'a pas encore été essayé sur la carte.**

![](Docs/diagramme_classes.png)
