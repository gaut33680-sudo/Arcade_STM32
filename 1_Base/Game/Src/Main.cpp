#include "App.h"
#include "Arcade.hpp"
#include "Platform.hpp"

// Main.java : point d'entrée. La vue affiche le menu ; le contrôleur lance le jeu choisi.
namespace {
Arcade g_arcade;  // allocation statique : aucun malloc dans tout le programme
}

extern "C" void Arcade_Main(void) {
    if (!g_arcade.init()) return;  // écran non détecté : main.c allume la LED rouge
    for (;;) g_arcade.step(platform::millis());
}
