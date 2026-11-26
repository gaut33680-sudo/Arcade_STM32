#pragma once
#include "Scene.hpp"

// Communication entre les deux cœurs (IPC = Inter-Processor Communication). [CM4 + CM7]
//
// La scène partagée est protégée par un verrou : on ne la lit ou ne l'écrit qu'entre lock()
// et unlock(). C'est l'équivalent de synchronized en Java, mais entre deux processeurs :
//   - carte : sémaphore matériel n°1 du STM32H747 (HSEM), voir Platform/STM32H747I-DISCO/Ipc_stm32.cpp ;
//   - PC    : std::mutex, voir Platform/Host/Ipc_host.cpp.
// Règle : garder le verrou le moins longtemps possible (une simple copie de la Scene).
namespace ipc {

void init();             // horloge du HSEM (chaque cœur l'appelle)
void lock();             // attend que le verrou soit libre, puis le prend
void unlock();           // le rend
SharedScene& shared();   // la scène en mémoire partagée (même adresse pour les deux cœurs)

}  // namespace ipc
