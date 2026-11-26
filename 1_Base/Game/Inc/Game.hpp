#pragma once
#include <cstdint>
#include "Canvas.hpp"
#include "Containers.hpp"
#include "Observer.hpp"

// GameState.java : états d'une partie (communs aux 3 jeux).
enum class GameState : unsigned char { Ready, Play, Pause, Lost, Win };

// Game.java : classe de base de TOUS les jeux d'arcade.
// Elle regroupe ce qui est commun : zone de jeu, état, score, vies, pause, boucle de jeu,
// abonnement de la vue à toutes les entités. Chaque jeu ne définit que ses règles.
//
// Embarqué : le thread "game-loop" (sleep(period)) devient step(nowMs), appelée en boucle ;
// les autres threads d'un jeu (ennemis, missiles) s'exécutent dans onStep(nowMs).
// Plus de verrou : tout se déroule dans la même boucle, l'un après l'autre.
class Game : public Observable {
public:
    static constexpr uint32_t WHITE = 0xFFFFFFFF;
    static constexpr uint32_t BLACK = 0xFF000000;

    // --- accesseurs ---
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    bool isAlive() const { return alive_; }
    bool isPlaying() const { return state_ == GameState::Play; }
    bool isPause() const { return state_ == GameState::Pause; }
    bool isWin() const { return state_ == GameState::Win; }
    bool isLost() const { return state_ == GameState::Lost; }
    bool isOver() const { return isWin() || isLost(); }
    GameState getState() const { return state_; }
    int getScore() const { return score_; }
    int getLives() const { return lives_; }

    // --- décor (dessiné par la vue sous les entités) ---
    virtual uint32_t getBackgroundColor() const { return WHITE; }
    virtual void paintBackground(Canvas& canvas, int x0, int y0) const { (void)canvas; (void)x0; (void)y0; }

    // --- commandes du joueur (par défaut sans effet) ---
    virtual void moveLeft() {}
    virtual void moveRight() {}
    virtual void moveUp() {}
    virtual void moveDown() {}
    virtual void action() {}
    void togglePlayPause();

    // --- cycle de vie ---
    virtual void start(uint32_t nowMs);  // ex-lancement des threads
    virtual void stop() { alive_ = false; }
    void step(uint32_t nowMs);           // ex-méthode run() de la boucle de jeu

    // Appelée par Enemies après chaque déplacement du bloc d'ennemis
    virtual void enemiesMoved() {}

    // --- Observer : la vue observe le jeu et chacune de ses entités ---
    void attach(Observer* o);
    void detach(Observer* o);
    void refresh();

protected:
    static constexpr int READY_MS = 1200;  // durée de l'écran "READY !"

    Game(int width, int height, int lives, int period);
    ~Game() = default;  // détruit uniquement par la fabrique, qui connaît le type exact

    virtual void tick() = 0;                               // un pas de jeu (état PLAY)
    virtual void resetRound() {}                           // nouvelle manche après une vie perdue
    virtual void onStep(uint32_t nowMs) { (void)nowMs; }   // autres "threads" du jeu

    void setState(GameState s);
    void addScore(int points);
    void loseLife();
    void win() { setState(GameState::Win); }
    uint32_t now() const { return nowMs_; }

    template <typename T>
    T& track(T& subject) {  // enregistre une entité auprès de la vue
        subjects_.add(&subject);
        if (viewer_ != nullptr) subject.add(viewer_);
        subject.notifyObserver();
        return subject;
    }
    void untrack(Observable& subject);  // oublie une entité détruite

    bool alive_ = true;
    GameState state_ = GameState::Ready;
    int score_ = 0;
    int lives_;

private:
    static constexpr int MAX_SUBJECTS = 40;
    int width_, height_, period_;
    int readyTicks_;
    uint32_t nextTickMs_ = 0;
    uint32_t nowMs_ = 0;
    FixedList<Observable, MAX_SUBJECTS> subjects_;
    Observer* viewer_ = nullptr;
};
