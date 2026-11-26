#ifndef ARCADE_APP_H
#define ARCADE_APP_H

/* Point d'entrée du jeu, appelé depuis le main.c (C) de la carte.
   À appeler APRÈS HAL_Init(), SystemClock_Config() (et MPU/caches).
   Démarre FreeRTOS : ne retourne qu'en cas d'échec de l'initialisation de l'écran. */

#ifdef __cplusplus
extern "C" {
#endif

void Arcade_Main(void);

#ifdef __cplusplus
}
#endif

#endif /* ARCADE_APP_H */
