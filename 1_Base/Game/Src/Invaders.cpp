#include "Invaders.hpp"
#include "Images.hpp"

Invaders::Invaders(Game& game, int maxPositionX) : Enemies(game, 100), maxPositionX_(maxPositionX) {
    for (int line = 0; line < 2; ++line) {
        for (int col = 0; col < 5; ++col) create(assets::INVADER, 50 + col * 40, 30 + line * 40);
    }
}

int Invaders::period() const {
    const int p = 20 + 8 * sprites_.size();
    return p > 25 ? p : 25;
}

void Invaders::move() {
    bool hitBorder = false;
    for (Entity* e : sprites_) {
        if (e->getX() + step_ < 0 || e->getX() + e->sizeX() + step_ > maxPositionX_) {
            hitBorder = true;
            break;
        }
    }
    if (hitBorder) {
        step_ = -step_;
        for (Entity* e : sprites_) e->move(0, 20);
    } else {
        for (Entity* e : sprites_) e->move(step_, 0);
    }
}
