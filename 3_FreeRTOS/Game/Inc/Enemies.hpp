#pragma once
#include <utility>  // std::forward
#include <cstdint>
#include "Config.hpp"
#include "Containers.hpp"
#include "Game.hpp"
#include "Task.hpp"

// Enemies.java : bloc d'ennemis animé périodiquement - COMMUN à Space Invaders (Invaders)
// et Pacman (Ghosts). Comme en Java (Enemies implements Runnable), le bloc a sa propre TÂCHE :
// toutes les period() ms, s'il le jeu est à l'état PLAY, il bouge puis prévient le jeu.
// Java : Enemies<T extends Entity> ; ici le patron (template) fixe aussi la capacité N.
template <typename T, int N>
class Enemies : private Task {
public:
    int getSpeed() const { return speed_; }
    const FixedList<T, N>& getList() const { return sprites_; }
    FixedList<T, N>& getList() { return sprites_; }
    bool isAlive() const { return alive_; }

    virtual void reset() {}  // ennemis replacés au départ (vie perdue)

    void start() { startTask("ennemis", cfg::PRIO_GAME); }  // ≈ new Thread(enemies).start()
    void stop() {                                            // appelé avec le verrou pris
        alive_ = false;
        stopTask();
    }

protected:
    Enemies(Game& game, int speed) : game_(game), speed_(speed) {}
    ~Enemies() {
        for (int i = 0; i < created_; ++i) reinterpret_cast<T*>(storage_[i])->T::~T();  // type exact connu
    }

    virtual int period() const { return speed_; }  // période courante, en ms
    virtual void move() = 0;                         // déplace le bloc d'ennemis

    void run() override {  // ex-Enemies.run() en Java
        TickType_t wake = xTaskGetTickCount();
        uint32_t ms = static_cast<uint32_t>(speed_);
        for (;;) {
            sleepUntil(wake, ms);  // ex-Thread.sleep(period())
            Synchronized lock;     // ex-synchronized (game.getLock())
            ms = static_cast<uint32_t>(period());  // Invaders accélère quand il en reste peu
            if (alive_ && game_.isAlive() && game_.isPlaying()) {
                move();
                game_.enemiesMoved();
            }
        }
    }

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
};
