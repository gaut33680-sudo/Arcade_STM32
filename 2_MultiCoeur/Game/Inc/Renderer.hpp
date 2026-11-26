#pragma once
#include "Canvas.hpp"
#include "Scene.hpp"

// Renderer : la moitié « dessin » de la vue. [CM7]
// Dessine une Scene reçue du Cortex-M4 : menu, ou partie (fond, décor, entités, score, vies,
// message d'état). C'est le code de l'ancien View::render(), qui lit maintenant la Scene au
// lieu des objets du jeu, qui sont dans la mémoire de l'autre cœur.
class Renderer {
public:
    void render(const Scene& scene, Canvas& canvas) const;
    void renderWaiting(Canvas& canvas) const;  // avant la première Scene : le M4 démarre

private:
    void renderMenu(const Scene& s, Canvas& canvas) const;
    void renderGame(const Scene& s, Canvas& canvas) const;
    static void paintMaze(const Scene& s, Canvas& canvas, int x0, int y0);  // ex-PacmanGame::paintBackground
};
