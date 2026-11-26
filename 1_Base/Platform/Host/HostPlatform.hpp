#pragma once
#include <cstdint>
#include "Platform.hpp"

// Contrôle de la plateforme simulée (PC) depuis les tests.
namespace host {

extern uint32_t nowMs;                // horloge simulée
extern platform::InputState input;    // état simulé du joystick / bouton

const uint32_t* frontBuffer();        // image actuellement "affichée"
bool savePPM(const char* path);       // capture d'écran (format PPM, lisible par Aperçu/GIMP)

}  // namespace host
