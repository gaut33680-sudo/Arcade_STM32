#pragma once
#include <cstdint>
#include "Platform.hpp"

// Contrôle de la plateforme simulée (PC) depuis les tests.
namespace host {

extern uint32_t nowMs;                         // horloge simulée (test séquentiel)
void setInput(const platform::InputState& s);  // état simulé du joystick / bouton (protégé par un mutex :
                                               // le test et le « cœur M4 » peuvent être deux threads)
uint32_t heartbeats();                         // nombre de clignotements de la LED du M4

const uint32_t* frontBuffer();        // image actuellement "affichée"
bool savePPM(const char* path);       // capture d'écran (format PPM, lisible par Aperçu/GIMP)

}  // namespace host
