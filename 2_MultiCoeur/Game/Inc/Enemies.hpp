#pragma once
#include <utility>  // std::forward
#include <cstdint>
#include "Containers.hpp"
#include "Game.hpp"

// Enemies.java : bloc d'ennemis animé périodiquement - COMMUN à Space Invaders (Invaders)
// et Pacman (Ghosts). Le thread (sleep(period())) devient step(nowMs) : le bloc ne bouge que
// lorsque le jeu est à l'état PLAY, puis prévient le jeu (enemiesMoved).
// Java : Enemies<T extends Entity> ; ici le patron (template) fixe aussi la capacité N.
template <typename T, int N>
class Enemies {
public:
    int getSpeed() const { return speed_; }
    const FixedList<T, N>& getList() const { return sprites_; }
    FixedList<T, N>& getList() { return sprites_; }
    bool isAlive() const { return alive_; }

    void kill() { alive_ = false; }  // arrête le "thread"
    virtual void reset() {}          // ennemis replacés au départ (vie perdue)

    void start(uint32_t nowMs) { nextMs_ = nowMs + static_cast<uint32_t>(period()); }

    void step(uint32_t nowMs) {  // ex-méthode run()
        if (!alive_ || !game_.isAlive() || static_cast<int32_t>(nowMs - nextMs_) < 0) return;
        nextMs_ = nowMs + static_cast<uint32_t>(period());
        if (!game_.isPlaying()) return;
        move();
        game_.enemiesMoved();
    }

protected:
    Enemies(Game& game, int speed) : game_(game), speed_(speed) {}
    ~Enemies() {
        for (int i = 0; i < created_; ++i) reinterpret_cast<T*>(storage_[i])->T::~T();  // type exact connu
    }

    virtual int period() const { return speed_; }  // période courante, en ms
    virtual void move() = 0;                         // déplace le bloc d'ennemis

    // Remplace "sprites.add(new T(...))" : construit l'ennemi dans un emplacement réservé
    template <typename... Args>
    T* create(Args&&... args) {  // arguments transmis tels quels (références comprises)
        if (created_ >= N) return nullptr;
        T* t = new (storage_[created_++]) T(std::forward<Args>(args)...);
        sprites_.add(t);
        return t;
    }

    Game& game_;
    FixedList<T, N> sprites_;
    bool alive_ = true;

private:
    alignas(T) unsigned char storage_[N][sizeof(T)];
    int created_ = 0;
    int speed_;
    uint32_t nextMs_ = 0;
};
