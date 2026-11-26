#pragma once
#include "Observer.hpp"

// Maze.java : modèle du labyrinthe de Pacman (murs, gommes, positions de départ).
// Observable : la vue est notifiée quand une gomme est mangée.
class Maze : public Observable {
public:
    // Java : TILE = 24 -> labyrinthe de 504 px de haut, trop grand pour l'écran de 480 px.
    static constexpr int TILE = 20;
    static constexpr int STEP = 4;  // pixels par pas (doit diviser TILE)
    static constexpr int ROWS = 21;
    static constexpr int COLS = 19;
    static constexpr int WIDTH = COLS * TILE;
    static constexpr int HEIGHT = ROWS * TILE;
    static constexpr int MAX_GHOSTS = 4;

    Maze();

    bool isWall(int col, int row) const;
    bool hasPellet(int col, int row) const { return grid_[row][col] == '.'; }
    bool canEnter(int col, int row, int dx, int dy) const {
        return (dx != 0 || dy != 0) && !isWall(col + dx, row + dy);
    }
    bool eat(int col, int row);
    int pelletsLeft() const { return pellets_; }
    void copyGrid(char out[ROWS][COLS]) const;  // pour la Scene de la tâche de dessin ('#' mur, '.' gomme)

    int getPacmanX() const { return pacmanX_; }
    int getPacmanY() const { return pacmanY_; }
    int ghostCount() const { return ghostCount_; }
    int getGhostStartX(int i) const { return ghostStarts_[i][0]; }
    int getGhostStartY(int i) const { return ghostStarts_[i][1]; }

private:
    char grid_[ROWS][COLS];
    int ghostStarts_[MAX_GHOSTS][2] = {};
    int ghostCount_ = 0;
    int pacmanX_ = 0, pacmanY_ = 0, pellets_ = 0;
};
