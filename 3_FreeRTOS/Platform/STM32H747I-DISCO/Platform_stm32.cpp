// Couche matérielle pour la carte STM32H747I-DISCO (cœur Cortex-M7) — commune aux trois jeux :
// écran en double tampon, joystick 4 directions, boutons WAKEUP et SEL.
// S'appuie sur le BSP officiel de ST (Drivers/BSP/STM32H747I-DISCO) :
//   - écran LCD 4" 800x480 piloté en DSI (mode vidéo) par le LTDC, framebuffer en SDRAM ;
//   - joystick 4 directions + appui central (SEL) et bouton WAKEUP.
#include "Platform.hpp"
#include "Config.hpp"

#include "stm32h747i_discovery.h"
#include "stm32h747i_discovery_lcd.h"

#include "FreeRTOS.h"
#include "task.h"

namespace {

// Double tampon en SDRAM : le BSP place la couche 0 à LCD_LAYER_0_ADDRESS (0xD0000000) ;
// le second tampon est placé 2 Mo plus loin (une image 800x480 ARGB8888 = 1,5 Mo).
constexpr uint32_t BACK_BUFFER_OFFSET = 0x00200000u;

uint32_t* g_front = nullptr;  // tampon affiché par le LTDC
uint32_t* g_back = nullptr;   // tampon dans lequel on dessine
uint32_t g_width = 0;
uint32_t g_height = 0;

int32_t bufferBytes() { return static_cast<int32_t>(g_width * g_height * 4u); }

// Effacement d'un tampon complet par le DMA2D (mode registre -> mémoire) :
// bien plus rapide qu'une boucle CPU sur 384 000 pixels.
void dma2dClear(uint32_t* pixels, int width, int height, uint32_t color) {
    const int32_t bytes = width * height * 4;

    // Cohérence du cache de données du Cortex-M7 : on recopie en SDRAM ce que le CPU
    // aurait encore en cache, puis on oublie ces lignes (le DMA2D écrit "dans le dos" du CPU).
    SCB_CleanInvalidateDCache_by_Addr(pixels, bytes);

    DMA2D->CR = DMA2D_R2M;                  // mode registre -> mémoire, interruptions off
    DMA2D->OPFCCR = DMA2D_OUTPUT_ARGB8888;
    DMA2D->OCOLR = color;
    DMA2D->OMAR = reinterpret_cast<uint32_t>(pixels);
    DMA2D->OOR = 0;                         // lignes contiguës
    DMA2D->NLR = (static_cast<uint32_t>(width) << DMA2D_NLR_PL_Pos) | static_cast<uint32_t>(height);
    DMA2D->CR |= DMA2D_CR_START;
    while ((DMA2D->CR & DMA2D_CR_START) != 0u) {
    }

    // Lignes éventuellement rechargées par anticipation pendant le transfert : à jeter.
    SCB_InvalidateDCache_by_Addr(pixels, bytes);
}

void waitPendingSwap() {
    // Le bit VBR est remis à 0 par le matériel une fois le changement de tampon effectué
    // (pendant le retour de balayage vertical). Garde-fou de 100 ms.
    // Sous FreeRTOS, on attend « passivement » (vTaskDelay) : pendant ce temps, le processeur
    // est rendu aux autres tâches au lieu de tourner en rond.
    const uint32_t start = HAL_GetTick();
    while ((LTDC->SRCR & LTDC_SRCR_VBR) != 0u && (HAL_GetTick() - start) < 100u) {
        if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) vTaskDelay(1);
    }
}

}  // namespace

namespace platform {

uint32_t millis() { return HAL_GetTick(); }

// --- Entrées ------------------------------------------------------------------------

void inputInit() {
    BSP_JOY_Init(JOY1, JOY_MODE_GPIO, JOY_ALL);
    BSP_PB_Init(BUTTON_WAKEUP, BUTTON_MODE_GPIO);
}

InputState inputRead() {
    // Le BSP renvoie une seule direction à la fois (c'est un joystick à un seul levier)
    const int32_t joy = BSP_JOY_GetState(JOY1, JOY_ALL);
    InputState s{};
    const bool left = (joy == static_cast<int32_t>(JOY_LEFT));
    const bool right = (joy == static_cast<int32_t>(JOY_RIGHT));
    const bool up = (joy == static_cast<int32_t>(JOY_UP));
    const bool down = (joy == static_cast<int32_t>(JOY_DOWN));
    s.left = cfg::JOYSTICK_SWAP_LR ? right : left;
    s.right = cfg::JOYSTICK_SWAP_LR ? left : right;
    s.up = cfg::JOYSTICK_SWAP_UD ? down : up;
    s.down = cfg::JOYSTICK_SWAP_UD ? up : down;
    s.select = (joy == static_cast<int32_t>(JOY_SEL));
    s.button = (BSP_PB_GetState(BUTTON_WAKEUP) != 0);  // bouton WAKEUP : actif à l'état haut
    return s;
}

// --- Écran ----------------------------------------------------------------------------

bool displayInit() {
    // Initialise SDRAM, LTDC, DSI et le contrôleur de l'écran (OTM8009A ou NT35510,
    // détecté automatiquement par le BSP). Format des pixels : ARGB8888.
    if (BSP_LCD_Init(0, LCD_ORIENTATION_LANDSCAPE) != BSP_ERROR_NONE) return false;
    BSP_LCD_GetXSize(0, &g_width);
    BSP_LCD_GetYSize(0, &g_height);

    const uint32_t base = hlcd_ltdc.LayerCfg[0].FBStartAdress;
    g_front = reinterpret_cast<uint32_t*>(base);
    g_back = reinterpret_cast<uint32_t*>(base + BACK_BUFFER_OFFSET);

    dma2dClear(g_front, static_cast<int>(g_width), static_cast<int>(g_height), 0xFF000000u);
    dma2dClear(g_back, static_cast<int>(g_width), static_cast<int>(g_height), 0xFF000000u);
    return true;
}

int displayWidth() { return static_cast<int>(g_width); }
int displayHeight() { return static_cast<int>(g_height); }

uint32_t* displayBeginFrame() {
    // Tant que l'échange demandé à l'image précédente n'a pas eu lieu, l'ancien tampon
    // avant est encore lu par le LTDC : on ne doit pas dessiner dedans.
    waitPendingSwap();
    return g_back;
}

void displayEndFrame() {
    // Si la SDRAM est en cache "write-back", les pixels doivent quitter le cache
    // avant que le LTDC ne les lise (sans effet en "write-through").
    SCB_CleanDCache_by_Addr(g_back, bufferBytes());

    // Échange des tampons au prochain retour de balayage (pas de déchirure d'image).
    // La couche 0 du HAL correspond aux registres LTDC_Layer1.
    LTDC_Layer1->CFBAR = reinterpret_cast<uint32_t>(g_back);
    hlcd_ltdc.LayerCfg[0].FBStartAdress = reinterpret_cast<uint32_t>(g_back);  // BSP cohérent
    LTDC->SRCR = LTDC_SRCR_VBR;

    uint32_t* tmp = g_front;
    g_front = g_back;
    g_back = tmp;
}

Canvas::ClearFn displayClearFunction() { return &dma2dClear; }

}  // namespace platform
