#include "Spaceinvaders.hpp"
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

// --- "threads" ---------------------------------------------------------------------------
void Spaceinvaders::start(uint32_t nowMs) {
    Game::start(nowMs);
    enemies_.start(nowMs);
    nextBulletMs_ = nowMs + 10;
}

void Spaceinvaders::stop() {
    Game::stop();
    enemies_.kill();
}

void Spaceinvaders::onStep(uint32_t nowMs) {
    enemies_.step(nowMs);  // ex-thread "invaders"
    int budget = 8;        // ex-threads "bullet" : un pas toutes les 10 ms
    while (static_cast<int32_t>(nowMs - nextBulletMs_) >= 0 && budget-- > 0) {
        nextBulletMs_ += 10;
        if (!isPlaying()) continue;
        const FixedList<Bullet, MAX_BULLETS> snapshot = bullets_;
        for (Bullet* b : snapshot) {
            if (b->isAlive()) b->move(0, b->getSpeed());
        }
    }
    if (budget < 0) nextBulletMs_ = nowMs;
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
