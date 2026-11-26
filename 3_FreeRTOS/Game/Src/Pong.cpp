#include "Pong.hpp"
#include "Images.hpp"

Pong::Pong() : Game(SIZE, SIZE, 3, 10), ball_(assets::BALL, 0, 0), paddle_(assets::PADDLE, 200, 300, SIZE) {
    track(ball_);
    track(paddle_);
}

void Pong::tick() {
    if (ball_.getX() + ball_.sizeX() >= SIZE) speedX_ = -SPEED;
    if (ball_.getX() <= 0) speedX_ = SPEED;
    if (ball_.getY() <= 0) speedY_ = SPEED;

    // la balle touche la raquette en descendant : rebond (une seule fois, elle repart vers le haut)
    if (speedY_ > 0 && ball_.collides(paddle_)) {
        speedY_ = -SPEED;
        addScore(1);
        if (score_ >= REBOUNDS_TO_WIN) {
            win();
            return;
        }
    }
    ball_.move(speedX_, speedY_);

    // la balle est passée sous la raquette
    if (ball_.getY() > paddle_.getY()) loseLife();
}

void Pong::resetRound() {
    ball_.setX(0);
    ball_.setY(0);
    speedX_ = SPEED;
    speedY_ = SPEED;
    ball_.notifyObserver();
}
