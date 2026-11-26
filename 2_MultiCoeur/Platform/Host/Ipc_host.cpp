// Communication entre les « deux cœurs » sur PC : le sémaphore matériel est remplacé par
// un std::mutex. Les tests font tourner le M4 et le M7 dans deux threads (sim_threads.cpp).
// Variable d'environnement ARCADE_SANS_VERROU=1 : le verrou ne fait plus rien (démonstration
// de ce qui arrive sans synchronisation : ThreadSanitizer détecte la course).
#include <cstdlib>
#include <mutex>

#include "Ipc.hpp"

namespace {
std::mutex g_hsem;
SharedScene g_sharedScene{};
const bool g_noLock = std::getenv("ARCADE_SANS_VERROU") != nullptr;
}  // namespace

namespace ipc {

void init() {}
void lock() {
    if (!g_noLock) g_hsem.lock();
}
void unlock() {
    if (!g_noLock) g_hsem.unlock();
}
SharedScene& shared() { return g_sharedScene; }

}  // namespace ipc
