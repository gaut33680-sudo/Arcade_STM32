#pragma once
#include <cstdint>
#include "Renderer.hpp"
#include "Scene.hpp"

// ArcadeM7 : la boucle principale du Cortex-M7 (le cœur de l'AFFICHAGE). [CM7]
// Toutes les 16 ms, regarde si le M4 a publié une nouvelle Scene ; si oui, la recopie
// (sous verrou), puis la dessine (hors verrou) dans le tampon caché et l'affiche.
class ArcadeM7 {
public:
    bool init();                // écran
    void step(uint32_t nowMs);  // à appeler en boucle
    bool receive();             // copie la nouvelle Scene du M4, s'il y en a une (true)

    uint32_t framesRendered() const { return frames_; }
    uint32_t lastVersion() const { return lastVersion_; }

private:
    void draw(bool waiting);

    Renderer renderer_;
    Scene scene_{};             // copie locale de la dernière Scene reçue
    uint32_t lastVersion_ = 0;  // version de cette copie (0 = rien reçu)
    uint32_t nextFrameMs_ = 0;
    uint32_t frames_ = 0;
    bool waitingShown_ = false;
};
