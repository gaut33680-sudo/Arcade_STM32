#pragma once
#include "Platform.hpp"

// Contrôle de la plateforme simulée (PC) depuis la tâche de test.
namespace host {
void setInput(const platform::InputState& s);  // joystick simulé
bool savePPM(const char* path);                // capture de l'image affichée
}  // namespace host
