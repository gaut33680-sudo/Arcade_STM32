#pragma once
#include <cstdint>
#include "Containers.hpp"
#include "GameState.hpp"
#include "Observer.hpp"
#include "Platform.hpp"
#include "Task.hpp"

// Game.java : classe de base de TOUS les jeux d'arcade.
// Elle regroupe ce qui est commun : zone de jeu, état, score, vies, pause, boucle de jeu,
// abonnement de la vue à toutes les entités. Chaque jeu ne définit que ses règles.
//
// Version FreeRTOS : comme en Java (Game implements Runnable), la boucle du jeu est une TÂCHE.
// start() la crée (≈ new Thread(this).start()), run() est la boucle (sleep + synchronized),
// stop() la supprime. Les jeux qui ont d'autres « threads » (ennemis, missiles) redéfinissent
// start() et stop() pour lancer et arrêter leurs propres tâches.
class Game : public Observable, private Task {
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

    // --- commandes du joueur (par défaut sans effet) ---
    virtual void moveLeft() {}
    virtual void moveRight() {}
    virtual void moveUp() {}
    virtual void moveDown() {}
    virtual void action() {}
    void togglePlayPause();

    // --- cycle de vie ---
    virtual void start();  // lance la tâche « boucle du jeu » (≈ Thread.start())
    virtual void stop();   // arrête toutes les tâches du jeu (appelé avec le verrou pris)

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

    void setState(GameState s);
    void addScore(int points);
    void loseLife();
    void win() { setState(GameState::Win); }
    static uint32_t now() { return platform::millis(); }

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
    void run() override;  // ex-Game.run() en Java : la boucle du jeu

    static constexpr int MAX_SUBJECTS = 40;
    int width_, height_, period_;
    int readyTicks_;
    FixedList<Observable, MAX_SUBJECTS> subjects_;
    Observer* viewer_ = nullptr;
};
