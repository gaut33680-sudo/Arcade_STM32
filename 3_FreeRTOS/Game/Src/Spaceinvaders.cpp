#include "Spaceinvaders.hpp"
#include "Config.hpp"
#include "Images.hpp"
#include "Random.hpp"

Spaceinvaders::Spaceinvaders()
    : Game(SIZE, SIZE, 3, 15), sprite_(assets::SHIP, 200, SHIP_Y, SIZE), enemies_(*this, SIZE) {
    track(sprite_);
    for (Entity* e : enemies_.getList()) track(*e);
}

// L'action de Space Invaders est de tirer (avec un délai minimal entre deux tirs).
void Spaceinvaders::action() {
    if (state_ != GameState::Play || (hasShot_ && now() - lastShotMs_ < FIRE_DELAY_MS)) return;
    hasShot_ = true;
    lastShotMs_ = now();
    launchBullet(sprite_.getX() + sprite_.sizeX() / 2 - 1, sprite_.getY() - 20, -5);
}

void Spaceinvaders::launchBullet(int x, int y, int speed) {
    Bullet* bullet = pool_.create(speed, assets::SHOOT, x, y, SIZE);
    if (bullet == nullptr) return;  // réserve pleine : tir ignoré
    bullets_.add(bullet);
    track(*bullet);
}

int Spaceinvaders::enemyBullets() const {
    int n = 0;
    for (const Bullet* b : bullets_) {
        if (b->getSpeed() > 0) ++n;
    }
    return n;
}

// --- tâches (ex-threads "invaders" et "bullet") -------------------------------------------
void Spaceinvaders::start() {
    Game::start();                                         // boucle du jeu
    enemies_.start();                                      // bloc d'envahisseurs
    bulletsTask_.startTask("missiles", cfg::PRIO_GAME);    // missiles
}

void Spaceinvaders::stop() {
    bulletsTask_.stopTask();
    enemies_.stop();
    Game::stop();
}

void Spaceinvaders::BulletsTask::run() {
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        sleepUntil(wake, 10);  // ex-Thread.sleep(10) de Bullet.run()
        Synchronized lock;
        game_.moveBullets();
    }
}

void Spaceinvaders::moveBullets() {
    if (!isPlaying()) return;
    const FixedList<Bullet, MAX_BULLETS> snapshot = bullets_;
    for (Bullet* b : snapshot) {
        if (b->isAlive()) b->move(0, b->getSpeed());
    }
}

// --- règles -------------------------------------------------------------------------------
void Spaceinvaders::tick() {
    for (Entity* e : enemies_.getList()) {  // un envahisseur tire au hasard
        if (enemyBullets() < MAX_ENEMY_BULLETS && Random::instance().nextInt(1000) < SHOOT_PER_MILLE) {
            launchBullet(e->getX() + e->sizeX() / 2, e->getY() + e->sizeY(), 2);
        }
    }
    collisions();
    if (state_ == GameState::Play && enemies_.getList().isEmpty()) win();
}

// Après chaque déplacement du bloc : un envahisseur a-t-il atteint le vaisseau ?
void Spaceinvaders::enemiesMoved() {
    for (const Entity* e : enemies_.getList()) {
        if (e->getY() + e->sizeY() >= sprite_.getY()) {
            lives_ = 0;
            setState(GameState::Lost);
            return;
        }
    }
}

void Spaceinvaders::collisions() {
    const FixedList<Bullet, MAX_BULLETS> snapshot = bullets_;  // (Java : CopyOnWriteArrayList)
    for (Bullet* bullet : snapshot) {
        if (!bullet->isAlive()) {  // sorti de l'écran : on l'oublie
            discardBullet(bullet);
            continue;
        }
        if (bullet->getSpeed() > 0) {  // missile ennemi <-> vaisseau
            if (bullet->collides(sprite_)) {
                discardBullet(bullet);
                loseLife();
                return;
            }
        } else {  // missile du joueur <-> envahisseur
            for (Entity* enemy : enemies_.getList()) {
                if (bullet->collides(*enemy)) {
                    enemies_.getList().remove(enemy);
                    enemy->kill();
                    untrack(*enemy);
                    discardBullet(bullet);
                    addScore(10);
                    break;
                }
            }
        }
    }
}

void Spaceinvaders::discardBullet(Bullet* b) {
    if (b->isAlive()) b->kill();
    untrack(*b);
    bullets_.remove(b);
    pool_.destroy(b);  // l'emplacement redevient libre
}

void Spaceinvaders::resetRound() {
    const FixedList<Bullet, MAX_BULLETS> snapshot = bullets_;
    for (Bullet* b : snapshot) discardBullet(b);
    sprite_.setX(200);
    sprite_.notifyObserver();
}
