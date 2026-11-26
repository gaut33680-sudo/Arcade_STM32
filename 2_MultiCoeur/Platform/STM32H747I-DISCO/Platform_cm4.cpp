// Couche matérielle du Cortex-M4 (version double cœur) : joystick, bouton WAKEUP, LED bleue.
//
// Les broches sont configurées par le Cortex-M7 au démarrage (BSP_JOY_Init, BSP_PB_Init et
// BSP_LED_Init dans main.c), AVANT de réveiller le M4 : configurer un même port GPIO depuis
// les deux cœurs en même temps pourrait corrompre ses registres (lecture-modification-écriture).
// Le M4 se contente donc de LIRE les broches (registre IDR) et d'inverser la LED (registre BSRR,
// écriture atomique).
//
// Broches (schéma de la carte, voir stm32h747i_discovery.h) :
//   joystick : PK2 = SEL, PK3 = bas, PK4 = gauche, PK5 = droite, PK6 = haut (à 0 quand appuyé)
//   WAKEUP   : PC13 (à 1 quand appuyé)
//   LED bleue: PI15 (LED4)
#include "Platform.hpp"
#include "Config.hpp"

#include "stm32h7xx_hal.h"

namespace {
bool pressed(GPIO_TypeDef* port, uint16_t pin) { return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET; }
uint32_t g_nextBlinkMs = 0;
}  // namespace

namespace platform {

uint32_t millis() { return HAL_GetTick(); }

void inputInit() {
    // Chaque cœur active SES horloges (registres RCC propres au CPU2) : sans risque de conflit.
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOI_CLK_ENABLE();
    __HAL_RCC_GPIOK_CLK_ENABLE();
}

InputState inputRead() {
    // Comme BSP_JOY_GetState : une seule direction à la fois (premier contact trouvé).
    const bool sel = pressed(GPIOK, GPIO_PIN_2);
    const bool down = !sel && pressed(GPIOK, GPIO_PIN_3);
    const bool left = !sel && !down && pressed(GPIOK, GPIO_PIN_4);
    const bool right = !sel && !down && !left && pressed(GPIOK, GPIO_PIN_5);
    const bool up = !sel && !down && !left && !right && pressed(GPIOK, GPIO_PIN_6);
    InputState s{};
    s.left = cfg::JOYSTICK_SWAP_LR ? right : left;
    s.right = cfg::JOYSTICK_SWAP_LR ? left : right;
    s.up = cfg::JOYSTICK_SWAP_UD ? down : up;
    s.down = cfg::JOYSTICK_SWAP_UD ? up : down;
    s.select = sel;
    s.button = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET;  // WAKEUP : actif à l'état haut
    return s;
}

void heartbeat(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - g_nextBlinkMs) < 0) return;
    g_nextBlinkMs = nowMs + 500u;
    HAL_GPIO_TogglePin(GPIOI, GPIO_PIN_15);  // LED bleue : clignote 1 fois par seconde
}

}  // namespace platform
