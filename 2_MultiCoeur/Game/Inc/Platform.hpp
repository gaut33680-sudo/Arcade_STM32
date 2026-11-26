#pragma once
#include <cstdint>
#include "Canvas.hpp"

// Interface entre le jeu (portable) et le matériel.
// Chaque cible fournit sa propre implémentation de ces fonctions :
//   Platform/STM32H747I-DISCO/Platform_cm4.cpp  -> carte, Cortex-M4 : joystick, boutons, LED
//   Platform/STM32H747I-DISCO/Platform_cm7.cpp  -> carte, Cortex-M7 : écran (LCD DSI, double tampon)
//   Platform/Host/Platform_host.cpp             -> PC (simulation et tests)
// Chaque cœur n'utilise (et ne fournit) que les fonctions dont il a besoin.
namespace platform {

uint32_t millis();  // temps écoulé depuis le démarrage, en ms (HAL_GetTick sur la carte)

// --- Entrées : remplace le KeyListener Swing (joystick 4 directions + 2 boutons) -------------------------------------
struct InputState {
    bool left;
    bool right;
    bool up;
    bool down;
    bool button;  // bouton WAKEUP
    bool select;  // appui central du joystick (SEL)
};

void inputInit();         // [CM4]
InputState inputRead();   // [CM4]
void heartbeat(uint32_t nowMs);  // [CM4] fait clignoter la LED bleue : « le M4 tourne »

// --- Écran : double tampon [CM7] -----------------------------------------------------
bool displayInit();
int displayWidth();
int displayHeight();
uint32_t* displayBeginFrame();      // renvoie le tampon caché, prêt à être dessiné
void displayEndFrame();             // l'affiche au prochain retour de balayage
Canvas::ClearFn displayClearFunction();  // effacement accéléré (DMA2D) ou nullptr

}  // namespace platform
