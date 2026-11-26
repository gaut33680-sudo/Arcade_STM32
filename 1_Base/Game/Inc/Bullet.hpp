#pragma once
#include "Entity.hpp"

// Bullet.java : missile de Space Invaders. Il meurt en sortant de la zone de jeu.
// Java : un thread par missile (sleep(10)) ; ici Spaceinvaders::onStep() les fait avancer toutes les 10 ms.
class Bullet final : public Entity {
public:
    Bullet(int speed, const Image& image, int x, int y, int maxPositionY)
        : Entity(image, x, y), maxPositionY_(maxPositionY), speed_(speed) {}

    int getSpeed() const { return speed_; }

    void move(int shiftX, int shiftY) override {
        Entity::move(shiftX, shiftY);
        if (getY() < 0 || getY() > maxPositionY_) kill();
    }

private:
    int maxPositionY_;
    int speed_;
};
