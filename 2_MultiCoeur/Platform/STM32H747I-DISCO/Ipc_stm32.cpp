// Communication entre les deux cœurs sur la carte : mémoire partagée + sémaphore matériel.
// Ce fichier est compilé DEUX fois : une fois dans le programme du M4, une fois dans celui du M7.
#include "Ipc.hpp"

#include "stm32h7xx_hal.h"

namespace {

// Sémaphore n°0 : réservé au démarrage (le M7 réveille le M4). Le n°1 protège la Scene.
constexpr uint32_t HSEM_SCENE = 1u;

}  // namespace

// La Scene partagée : placée par les scripts .ld des DEUX programmes dans la section .shared,
// au tout début de la SRAM4 (0x38000000), une mémoire du domaine D3 accessible aux deux cœurs.
// NOLOAD : aucun des deux programmes ne l'initialise au démarrage (le M7 la met à zéro).
// Côté M7, cette zone est déclarée « non cacheable » dans le MPU (main.c) : sans cela, le M7
// pourrait relire une vieille copie gardée dans son cache de données au lieu de la mémoire.
__attribute__((section(".shared"), used)) SharedScene g_sharedScene;

namespace ipc {

void init() { __HAL_RCC_HSEM_CLK_ENABLE(); }

void lock() {
    // HAL_HSEM_FastTake : prend le sémaphore en un seul accès (le matériel note quel cœur
    // le possède). S'il est déjà pris par l'autre cœur, on réessaie : attente active très
    // courte, car l'autre cœur ne le garde que le temps de copier ~660 octets.
    while (HAL_HSEM_FastTake(HSEM_SCENE) != HAL_OK) {
    }
    __DMB();  // barrière mémoire : aucune lecture de la Scene ne doit passer avant la prise
}

void unlock() {
    __DMB();  // barrière mémoire : toutes les écritures de la Scene sont faites avant de rendre
    HAL_HSEM_Release(HSEM_SCENE, 0u);
}

SharedScene& shared() { return g_sharedScene; }

}  // namespace ipc
