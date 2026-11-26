#pragma once
#include "Enemies.hpp"
#include "Game.hpp"
#include "GridEntity.hpp"
#include "Maze.hpp"

// Ghosts.java : bloc de fantômes (spécialise Enemies) : ils se déplacent tous au hasard.
class Ghosts final : public Enemies<Ghost, Maze::MAX_GHOSTS> {
public:
    // Java : 4 px toutes les 40 ms avec des cases de 24 px ; 48 ms ici (cases de 20 px) pour la même vitesse en cases/s
    static constexpr int PERIOD_MS = 48;

    Ghosts(Game& game, const Maze& maze);
    void reset() override;

protected:
    void move() override;

private:
    const Maze& maze_;
};

// PacmanGame.java : le jeu Pacman. Java : boucle du jeu (30 ms) qui avance Pacman + thread des fantômes (40 ms).
class PacmanGame final : public Game {
public:
    static constexpr int PELLET_POINTS = 10;
    static constexpr int LOOP_MS = 36;  // Java : 30 ms avec des cases de 24 px (même vitesse en cases/s)
    static constexpr int GHOST_MARGIN = 5;  // Java : 6 px avec des cases de 24 px

    PacmanGame();

    const Maze& getMaze() const { return maze_; }
    const Pacman& getPacman() const { return pacman_; }
    const Ghosts& getEnemies() const { return enemies_; }

    void moveLeft() override { pacman_.moveLeft(); }
    void moveRight() override { pacman_.moveRight(); }
    void moveUp() override { pacman_.moveUp(); }
    void moveDown() override { pacman_.moveDown(); }

    // décor : labyrinthe et gommes
    uint32_t getBackgroundColor() const override { return BLACK; }
    void paintBackground(Canvas& canvas, int x0, int y0) const override;

    void start(uint32_t nowMs) override;
    void stop() override;
    void enemiesMoved() override { hitByGhost(); }

protected:
    void tick() override;
    void resetRound() override;
    void onStep(uint32_t nowMs) override { enemies_.step(nowMs); }  // ex-thread "ghosts"

private:
    bool hitByGhost();

    Maze maze_;
    Pacman pacman_;
    Ghosts enemies_;
};
