#ifndef ARCADE_APP_H
#define ARCADE_APP_H

/* Point d'entrée du jeu, appelable depuis le main.c (C) généré par STM32CubeIDE.
   À appeler APRÈS HAL_Init(), SystemClock_Config() (et MPU/caches si utilisés).
   Ne retourne qu'en cas d'échec de l'initialisation de l'écran. */

#ifdef __cplusplus
extern "C" {
#endif

void Arcade_Main(void);

#ifdef __cplusplus
}
#endif

#endif /* ARCADE_APP_H */
