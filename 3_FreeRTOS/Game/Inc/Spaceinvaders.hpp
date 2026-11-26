#pragma once
#include "Bullet.hpp"
#include "Containers.hpp"
#include "Entity.hpp"
#include "Game.hpp"
#include "Invaders.hpp"

// Spaceinvaders.java : jeu Space Invaders. Java : 1 thread de jeu (15 ms), 1 thread pour le bloc
// d'envahisseurs, 1 thread par missile ; ici 3 tâches FreeRTOS : jeu, envahisseurs, missiles.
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

    void start() override;
    void stop() override;
    void enemiesMoved() override;

protected:
    void tick() override;
    void resetRound() override;

private:
    void launchBullet(int x, int y, int speed);
    int enemyBullets() const;
    void collisions();
    void discardBullet(Bullet* b);
    void moveBullets();  // un pas de tous les missiles

    // En Java, chaque missile était un thread. Ici, une seule tâche fait avancer tous les
    // missiles toutes les 10 ms : 16 tâches de 3 Ko de pile pour des objets de 3 x 17 pixels
    // gaspilleraient la RAM, et le résultat à l'écran est le même.
    class BulletsTask final : public ::Task {  // ::Task : Game hérite déjà (en privé) de Task
    public:
        explicit BulletsTask(Spaceinvaders& game) : game_(game) {}

    private:
        void run() override;
        Spaceinvaders& game_;
    };

    Sprite sprite_;
    Invaders enemies_;
    Pool<Bullet, MAX_BULLETS> pool_;            // remplace "new Bullet(...)"
    FixedList<Bullet, MAX_BULLETS> bullets_;
    BulletsTask bulletsTask_{*this};
    uint32_t lastShotMs_ = 0;
    bool hasShot_ = false;
};
