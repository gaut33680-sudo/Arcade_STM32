#include "Entity.hpp"

void Entity::kill() {
    alive_ = false;
    notifyObserver();  // indispensable pour que la vue efface l'image
}

void Entity::move(int shiftX, int shiftY) {
    x_ += shiftX;
    y_ += shiftY;
    notifyObserver();
}

// Boîtes englobantes ; margin rétrécit chaque boîte pour ne compter que les vrais contacts.
bool Entity::collides(const Entity& e, int margin) const {
    const int xm1 = x_ + margin, ym1 = y_ + margin;
    const int xp1 = x_ + sizeX() - margin, yp1 = y_ + sizeY() - margin;
    const int xm2 = e.x_ + margin, ym2 = e.y_ + margin;
    const int xp2 = e.x_ + e.sizeX() - margin, yp2 = e.y_ + e.sizeY() - margin;
    return xm2 < xp1 && xm1 < xp2 && ym2 < yp1 && ym1 < yp2;
}
