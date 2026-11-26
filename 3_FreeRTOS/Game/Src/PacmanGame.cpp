#include "PacmanGame.hpp"

// --- Ghosts ------------------------------------------------------------------------------
Ghosts::Ghosts(Game& game, const Maze& maze) : Enemies(game, PERIOD_MS), maze_(maze) {
    for (int i = 0; i < maze.ghostCount(); ++i) create(maze.getGhostStartX(i), maze.getGhostStartY(i));
}

void Ghosts::move() {
    for (Ghost* g : sprites_) g->step(maze_);
}

void Ghosts::reset() {
    for (Ghost* g : sprites_) g->reset();
}

// --- PacmanGame --------------------------------------------------------------------------
PacmanGame::PacmanGame()
    : Game(Maze::WIDTH, Maze::HEIGHT, 3, LOOP_MS),
      pacman_(maze_.getPacmanX(), maze_.getPacmanY()),
      enemies_(*this, maze_) {
    track(maze_);
    track(pacman_);
    for (Ghost* g : enemies_.getList()) track(*g);
}

// --- tâches (ex-threads de la boucle du jeu et des fantômes) ----------------------------------
void PacmanGame::start() {
    Game::start();      // boucle du jeu (Pacman)
    enemies_.start();   // fantômes
}

void PacmanGame::stop() {
    enemies_.stop();
    Game::stop();
}

void PacmanGame::tick() {
    pacman_.step(maze_);
    const int half = Maze::TILE / 2;  // gomme sous le centre de Pacman
    if (maze_.eat((pacman_.getX() + half) / Maze::TILE, (pacman_.getY() + half) / Maze::TILE)) {
        addScore(PELLET_POINTS);
    }
    if (hitByGhost()) return;
    if (maze_.pelletsLeft() == 0) win();
}

// Pacman touche un fantôme : une vie en moins.
bool PacmanGame::hitByGhost() {
    if (!isPlaying()) return false;
    for (const Ghost* g : enemies_.getList()) {
        if (pacman_.collides(*g, GHOST_MARGIN)) {
            loseLife();
            return true;
        }
    }
    return false;
}

void PacmanGame::resetRound() {
    pacman_.reset();
    enemies_.reset();
}
