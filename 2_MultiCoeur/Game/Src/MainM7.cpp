#include "App.h"
#include "ArcadeM7.hpp"
#include "Ipc.hpp"
#include "Platform.hpp"

// Point d'entrée du Cortex-M7 (appelé par Firmware/Core/Src/main.c).
namespace {
ArcadeM7 g_arcade;  // allocation statique : aucun malloc
}

// Appelée par main.c AVANT de réveiller le M4 : la mémoire partagée n'est pas initialisée
// au démarrage (section NOLOAD), on la remet à zéro pendant que le M4 dort encore.
extern "C" void Arcade_SharedInit(void) {
    ipc::init();
    ipc::shared() = SharedScene{};
}

extern "C" void Arcade_Main(void) {
    if (!g_arcade.init()) return;  // écran non détecté : main.c allume la LED rouge
    for (;;) g_arcade.step(platform::millis());
}
