#pragma once
#include "Entity.hpp"
#include "Game.hpp"

// Pong.java : une balle, une raquette (Sprite commun), 5 rebonds pour gagner.
// La boucle de jeu (10 ms) vient de Game : il ne reste ici que les règles.
class Pong final : public Game {
public:
    static constexpr int SIZE = 400;
    static constexpr int SPEED = 2;  // pixels par pas (10 ms)
    static constexpr int REBOUNDS_TO_WIN = 5;

    Pong();

    const Entity& getBall() const { return ball_; }
    const Sprite& getPaddle() const { return paddle_; }

    void moveLeft() override { paddle_.moveLeft(); }
    void moveRight() override { paddle_.moveRight(); }

protected:
    void tick() override;
    void resetRound() override;

private:
    Entity ball_;
    Sprite paddle_;
    int speedX_ = SPEED, speedY_ = SPEED;
};
