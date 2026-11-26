#pragma once
#include "Entity.hpp"
#include "Maze.hpp"

// GridEntity.java : entité du labyrinthe (Pacman et fantômes) qui avance par pas de Maze::STEP px
// et ne peut changer de direction que lorsqu'elle est exactement sur une case.
class GridEntity : public Entity {
public:
    virtual void step(const Maze& maze) = 0;  // avance d'un pas
    virtual void reset();                      // retour à la position de départ

protected:
    GridEntity(const Image& image, int x, int y) : Entity(image, x, y), startX_(x), startY_(y) {}

    bool aligned() const { return x_ % Maze::TILE == 0 && y_ % Maze::TILE == 0; }
    int col() const { return x_ / Maze::TILE; }
    int row() const { return y_ / Maze::TILE; }

    int startX_, startY_;
    int dx_ = 0, dy_ = 0;  // direction courante
};

// Pacman.java : le joueur. moveXxx() mémorise la direction souhaitée ; step() avance d'un pas.
// Pacman ne tourne que sur une case ; le demi-tour est possible partout.
class Pacman final : public GridEntity {
public:
    Pacman(int x, int y);

    void moveRight() { wantX_ = 1;  wantY_ = 0; }
    void moveLeft()  { wantX_ = -1; wantY_ = 0; }
    void moveUp()    { wantX_ = 0;  wantY_ = -1; }
    void moveDown()  { wantX_ = 0;  wantY_ = 1; }

    void step(const Maze& maze) override;
    void reset() override;

private:
    int wantX_ = 0, wantY_ = 0;  // direction demandée
};

// Ghost.java : un fantôme, qui se déplace au hasard (nouvelle direction choisie sur une case).
class Ghost final : public GridEntity {
public:
    Ghost(int x, int y);
    void step(const Maze& maze) override;

private:
    void chooseDirection(const Maze& maze);
};
