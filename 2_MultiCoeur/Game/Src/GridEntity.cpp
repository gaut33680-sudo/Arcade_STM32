#include "GridEntity.hpp"
#include "Images.hpp"
#include "Random.hpp"

void GridEntity::reset() {
    x_ = startX_;
    y_ = startY_;
    dx_ = 0;
    dy_ = 0;
    notifyObserver();
}

// --- Pacman ------------------------------------------------------------------------------
Pacman::Pacman(int x, int y) : GridEntity(assets::PACMAN, x, y) {}

void Pacman::step(const Maze& maze) {
    const int wx = wantX_, wy = wantY_;
    if (aligned()) {
        if (maze.canEnter(col(), row(), wx, wy)) {  // tourne si la direction demandée est libre
            dx_ = wx;
            dy_ = wy;
        }
        if (!maze.canEnter(col(), row(), dx_, dy_)) {  // mur devant : on s'arrête
            dx_ = 0;
            dy_ = 0;
            return;
        }
    } else if ((dx_ != 0 || dy_ != 0) && wx == -dx_ && wy == -dy_) {
        dx_ = wx;  // demi-tour entre deux cases
        dy_ = wy;
    }
    move(dx_ * Maze::STEP, dy_ * Maze::STEP);
}

void Pacman::reset() {
    wantX_ = 0;
    wantY_ = 0;
    GridEntity::reset();
}

// --- Ghost -------------------------------------------------------------------------------
namespace {
const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
}

Ghost::Ghost(int x, int y) : GridEntity(assets::GHOST, x, y) {}

void Ghost::step(const Maze& maze) {
    if (aligned()) chooseDirection(maze);
    if (dx_ == 0 && dy_ == 0) return;
    move(dx_ * Maze::STEP, dy_ * Maze::STEP);
}

// Direction libre au hasard, sans demi-tour sauf en cul-de-sac.
void Ghost::chooseDirection(const Maze& maze) {
    int options[4][2];
    int n = 0;
    for (const auto& d : DIRS) {
        if (!(d[0] == -dx_ && d[1] == -dy_) && maze.canEnter(col(), row(), d[0], d[1])) {
            options[n][0] = d[0];
            options[n][1] = d[1];
            ++n;
        }
    }
    if (n == 0) {
        options[0][0] = -dx_;
        options[0][1] = -dy_;
        n = 1;
    }
    const int pick = Random::instance().nextInt(n);
    if (maze.canEnter(col(), row(), options[pick][0], options[pick][1])) {
        dx_ = options[pick][0];
        dy_ = options[pick][1];
    } else {
        dx_ = 0;
        dy_ = 0;
    }
}
