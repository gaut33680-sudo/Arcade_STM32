#include "App.h"
#include "ArcadeM4.hpp"
#include "Platform.hpp"

// Point d'entrée du Cortex-M4 (appelé par Firmware/CM4/main_cm4.c une fois réveillé par le M7).
namespace {
ArcadeM4 g_arcade;  // allocation statique : aucun malloc
}

extern "C" void Arcade_MainM4(void) {
    g_arcade.init();
    for (;;) g_arcade.step(platform::millis());
}
