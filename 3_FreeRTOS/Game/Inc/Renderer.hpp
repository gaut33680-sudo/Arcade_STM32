#pragma once
#include "Canvas.hpp"
#include "Scene.hpp"

// Renderer : la moitié « dessin » de la vue (tâche de dessin).
// Dessine une Scene : menu, ou partie (fond, décor, entités, score, vies, message d'état).
// Il ne lit que la Scene, jamais les objets du jeu : il peut donc dessiner sans le verrou.
class Renderer {
public:
    void render(const Scene& scene, Canvas& canvas) const;

private:
    void renderMenu(const Scene& s, Canvas& canvas) const;
    void renderGame(const Scene& s, Canvas& canvas) const;
    static void paintMaze(const Scene& s, Canvas& canvas, int x0, int y0);  // ex-PacmanGame::paintBackground
};
