#pragma once
#include "Bullet.hpp"
#include "Containers.hpp"
#include "Entity.hpp"
#include "Game.hpp"
#include "Invaders.hpp"

// Spaceinvaders.java : jeu Space Invaders. Java : 1 thread de jeu (15 ms), 1 thread pour le bloc
// d'envahisseurs, 1 thread par missile ; ici Game::step() + onStep() (envahisseurs, missiles).
class Spaceinvaders final : public Game {
public:
    static constexpr int SIZE = 400;
    static constexpr int SHIP_Y = 340;
    static constexpr int SHOOT_PER_MILLE = 3;  // Java : SHOOT_PROBABILITY = 0.003 par envahisseur et par pas
    static constexpr int MAX_ENEMY_BULLETS = 4;
    static constexpr uint32_t FIRE_DELAY_MS = 300;
    static constexpr int MAX_BULLETS = 16;     // taille de la réserve de missiles

    Spaceinvaders();

    const Invaders& getEnemies() const { return enemies_; }
    const FixedList<Bullet, MAX_BULLETS>& getBullets() const { return bullets_; }
    const Sprite& getSprite() const { return sprite_; }

    void moveLeft() override { sprite_.moveLeft(); }
    void moveRight() override { sprite_.moveRight(); }
    void action() override;  // tirer

    void start(uint32_t nowMs) override;
    void stop() override;
    void enemiesMoved() override;

protected:
    void tick() override;
    void resetRound() override;
    void onStep(uint32_t nowMs) override;  // missiles : un pas toutes les 10 ms

private:
    void launchBullet(int x, int y, int speed);
    int enemyBullets() const;
    void collisions();
    void discardBullet(Bullet* b);

    Sprite sprite_;
    Invaders enemies_;
    Pool<Bullet, MAX_BULLETS> pool_;            // remplace "new Bullet(...)"
    FixedList<Bullet, MAX_BULLETS> bullets_;
    uint32_t lastShotMs_ = 0;
    bool hasShot_ = false;
    uint32_t nextBulletMs_ = 0;
};
