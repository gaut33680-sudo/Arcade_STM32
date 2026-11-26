#pragma once
#include <cstdint>
#include "Controller.hpp"
#include "Scene.hpp"
#include "View.hpp"

// ArcadeM4 : la boucle principale du Cortex-M4 (le cœur du JEU). [CM4]
// Lit le joystick, fait avancer la partie, et publie une nouvelle Scene pour le Cortex-M7
// chaque fois que quelque chose a changé. Ne dessine rien.
class ArcadeM4 {
public:
    ArcadeM4() : controller_(view_) {}

    bool init();                // entrées, menu
    void step(uint32_t nowMs);  // à appeler en boucle

    Controller& controller() { return controller_; }
    const View& view() const { return view_; }
    uint32_t scenesPublished() const { return published_; }

private:
    void publish();

    View view_;  // construite AVANT le contrôleur
    Controller controller_;
    Scene scene_{};  // photo préparée ici, hors verrou, puis recopiée en mémoire partagée
    uint32_t nextInputMs_ = 0;
    uint32_t published_ = 0;
};
