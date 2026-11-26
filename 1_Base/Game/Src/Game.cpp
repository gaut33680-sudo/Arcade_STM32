#include "Game.hpp"

Game::Game(int width, int height, int lives, int period)
    : Observable(Kind::Game), lives_(lives), width_(width), height_(height), period_(period),
      readyTicks_(READY_MS / period) {}

void Game::setState(GameState s) {
    state_ = s;
    notifyObserver();
}

void Game::addScore(int points) {
    score_ += points;
    notifyObserver();
}

// Une vie en moins : fin de partie, ou nouvelle manche après "READY !".
void Game::loseLife() {
    --lives_;
    if (lives_ <= 0) {
        lives_ = 0;
        setState(GameState::Lost);
    } else {
        resetRound();
        readyTicks_ = READY_MS / period_;
        setState(GameState::Ready);
    }
}

// Bascule Play <-> Pause (sans effet dans les autres états).
void Game::togglePlayPause() {
    if (state_ == GameState::Play) setState(GameState::Pause);
    else if (state_ == GameState::Pause) setState(GameState::Play);
}

void Game::start(uint32_t nowMs) {
    nowMs_ = nowMs;
    nextTickMs_ = nowMs + static_cast<uint32_t>(period_);
}

// Boucle de jeu : un pas toutes les period_ ms (rattrapage limité en cas de retard),
// puis les autres tâches périodiques du jeu (ennemis, missiles).
void Game::step(uint32_t nowMs) {
    nowMs_ = nowMs;
    if (!alive_) return;
    int budget = 8;
    while (static_cast<int32_t>(nowMs - nextTickMs_) >= 0) {
        if (budget-- == 0) {  // trop de retard (arrêt au débogueur...) : on se recale
            nextTickMs_ = nowMs;
            break;
        }
        nextTickMs_ += static_cast<uint32_t>(period_);
        if (state_ == GameState::Ready) {
            if (--readyTicks_ <= 0) setState(GameState::Play);
        } else if (state_ == GameState::Play) {
            tick();
        }
    }
    onStep(nowMs);
}

void Game::untrack(Observable& subject) {
    subjects_.remove(&subject);
    if (viewer_ != nullptr) subject.remove(viewer_);
}

void Game::attach(Observer* o) {
    viewer_ = o;
    add(o);
    for (Observable* s : subjects_) s->add(o);
}

void Game::detach(Observer* o) {
    viewer_ = nullptr;
    remove(o);
    for (Observable* s : subjects_) s->remove(o);
}

// Notifie la vue de l'état courant (affichage initial).
void Game::refresh() {
    for (Observable* s : subjects_) s->notifyObserver();
    notifyObserver();
}
