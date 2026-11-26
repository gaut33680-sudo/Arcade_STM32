#include "App.h"
#include "Arcade.hpp"

#include "FreeRTOS.h"
#include "task.h"

// Main.java : point d'entrée, appelé par Firmware/Core/Src/main.c.
namespace {
Arcade g_arcade;  // allocation statique : aucun malloc (ni pour FreeRTOS)
}

extern "C" void Arcade_Main(void) {
    if (!g_arcade.init()) return;  // écran non détecté : main.c allume la LED rouge
    g_arcade.start();
    vTaskStartScheduler();  // FreeRTOS prend la main et ne la rend jamais
}
