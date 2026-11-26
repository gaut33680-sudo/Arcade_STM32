#pragma once
#include <cstdint>
#include "Controller.hpp"
#include "View.hpp"

// Main.java : crée la vue puis le contrôleur ; la super-boucle remplace les threads Java.
class Arcade {
public:
    Arcade() : controller_(view_) {}

    bool init();               // écran, entrées, menu
    void step(uint32_t nowMs); // à appeler en boucle

    Controller& controller() { return controller_; }
    const View& view() const { return view_; }
    uint32_t framesRendered() const { return frames_; }

private:
    View view_;  // construite AVANT le contrôleur
    Controller controller_;
    uint32_t nextInputMs_ = 0;
    uint32_t nextFrameMs_ = 0;
    uint32_t frames_ = 0;
};
