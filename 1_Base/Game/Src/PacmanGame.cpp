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

void PacmanGame::paintBackground(Canvas& canvas, int x0, int y0) const {
    const int t = Maze::TILE;
    for (int r = 0; r < Maze::ROWS; ++r) {
        for (int c = 0; c < Maze::COLS; ++c) {
            if (maze_.isWall(c, r)) {
                canvas.fillRect(x0 + c * t + 1, y0 + r * t + 1, t - 2, t - 2, 0xFF2846FF);  // Color(40, 70, 255)
            } else if (maze_.hasPellet(c, r)) {
                canvas.fillCircle(x0 + c * t + t / 2, y0 + r * t + t / 2, 2, 0xFFFFCDAF);  // Color(255, 205, 175)
            }
        }
    }
}

void PacmanGame::start(uint32_t nowMs) {
    Game::start(nowMs);
    enemies_.start(nowMs);
}

void PacmanGame::stop() {
    Game::stop();
    enemies_.kill();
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
