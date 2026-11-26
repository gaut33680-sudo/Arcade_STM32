#ifndef ARCADE_APP_H
#define ARCADE_APP_H

/* Points d'entrée du jeu (C++), appelés depuis les main.c (C) de chaque cœur. */

#ifdef __cplusplus
extern "C" {
#endif

/* Cortex-M7 (Firmware/Core/Src/main.c) */
void Arcade_SharedInit(void); /* à appeler avant de réveiller le M4 */
void Arcade_Main(void);       /* affichage ; ne retourne qu'en cas d'échec de l'écran */

/* Cortex-M4 (Firmware/CM4/main_cm4.c) */
void Arcade_MainM4(void);     /* jeu ; ne retourne jamais */

#ifdef __cplusplus
}
#endif

#endif /* ARCADE_APP_H */
