#pragma once
#include "Image.hpp"
#include "Observer.hpp"

// Entity.java : entité dessinable - COMMUNE aux 3 jeux.
// Observable : la vue est notifiée à chaque déplacement ou destruction.
class Entity : public Observable {
public:
    Entity(const Image& image, int x, int y) : Observable(Kind::Entity), x_(x), y_(y), image_(&image) {}

    const Image& getImage() const { return *image_; }
    int getX() const { return x_; }
    int getY() const { return y_; }
    void setX(int x) { x_ = x; }
    void setY(int y) { y_ = y; }
    int sizeX() const { return image_->width; }
    int sizeY() const { return image_->height; }
    bool isAlive() const { return alive_; }

    void kill();
    virtual void move(int shiftX, int shiftY);  // redéfinie par Bullet
    bool collides(const Entity& e, int margin = 0) const;

protected:
    int x_, y_;
    const Image* image_;
    bool alive_ = true;
};

// Sprite.java : lutin horizontal piloté au joystick - COMMUN à Pong (raquette) et
// Space Invaders (vaisseau). 10 px par commande, sans sortir de la zone.
class Sprite : public Entity {
public:
    static constexpr int STEP = 10;

    Sprite(const Image& image, int x, int y, int maxPositionX) : Entity(image, x, y), maxPositionX_(maxPositionX) {}

    void moveRight() { if (getX() + sizeX() + STEP <= maxPositionX_) move(STEP, 0); }
    void moveLeft() { if (getX() - STEP >= 0) move(-STEP, 0); }

private:
    int maxPositionX_;
};
