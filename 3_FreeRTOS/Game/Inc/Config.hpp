#pragma once
#include <cstdint>

// Réglages du portage (écran, cadences, boutons). Les règles des jeux restent dans leurs classes.
namespace cfg {

constexpr int SCREEN_W = 800;  // écran de la STM32H747I-DISCO
constexpr int SCREEN_H = 480;

constexpr uint32_t INPUT_MS = 33;         // scrutation du joystick (~30/s, comme la répétition d'une touche)
constexpr uint32_t FRAME_MS = 16;         // rafraîchissement de l'écran (~60 images/s)
constexpr uint32_t LONG_PRESS_MS = 1500;  // appui long sur SEL = retour au menu

// À passer à true si une direction paraît inversée selon la tenue de la carte.
constexpr bool JOYSTICK_SWAP_LR = false;
constexpr bool JOYSTICK_SWAP_UD = false;

}  // namespace cfg

// Priorités des tâches FreeRTOS (plus grand = plus prioritaire ; 0 = tâche « idle »)
namespace cfg {
constexpr unsigned PRIO_INPUT = 3;   // joystick : doit réagir tout de suite
constexpr unsigned PRIO_GAME = 2;    // boucle du jeu, ennemis, missiles
constexpr unsigned PRIO_RENDER = 1;  // dessin : peut attendre, le jeu passe avant
}  // namespace cfg
