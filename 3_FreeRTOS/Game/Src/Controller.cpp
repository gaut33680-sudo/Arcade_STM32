#include "Controller.hpp"
#include "Config.hpp"
#include "Random.hpp"

// Arrête la partie en cours et détache la vue.
void Controller::stopCurrent() {
    if (game_ != nullptr) {
        game_->stop();
        game_->detach(&view_);
        factory_.release();
        game_ = nullptr;
    }
}

void Controller::showMenu() {
    stopCurrent();
    view_.showMenu();
}

// (Re)démarre une partie du type donné : l'instanciation est déléguée à la fabrique.
void Controller::newGame(TypeGame type) {
    stopCurrent();
    type_ = type;
    game_ = &factory_.createGame(type);
    view_.setGame(*game_);
    game_->attach(&view_);
    game_->refresh();
    game_->start();  // crée les tâches du jeu (elles démarreront quand on rendra le verrou)
}

void Controller::poll(uint32_t nowMs) {
    const platform::InputState in = platform::inputRead();
    const auto pressed = [&](bool platform::InputState::*b) { return in.*b && !(last_.*b); };

    // L'instant des actions du joueur rend le hasard imprévisible d'une partie à l'autre
    if (pressed(&platform::InputState::left) || pressed(&platform::InputState::right) ||
        pressed(&platform::InputState::up) || pressed(&platform::InputState::down) ||
        pressed(&platform::InputState::button) || pressed(&platform::InputState::select)) {
        Random::instance().mix(nowMs);
    }

    // --- menu ---
    if (game_ == nullptr) {
        if (pressed(&platform::InputState::up)) view_.selectPrevious();
        if (pressed(&platform::InputState::down)) view_.selectNext();
        if (pressed(&platform::InputState::select) || pressed(&platform::InputState::button)) {
            newGame(view_.getTypeGame());
        }
        last_ = in;
        selArmed_ = false;
        return;
    }

    // --- SEL : court = pause (P) ou rejouer (Entrée) ; long = retour au menu ---
    if (pressed(&platform::InputState::select)) {
        selArmed_ = true;
        selLongDone_ = false;
        selPressMs_ = nowMs;
    }
    if (in.select && selArmed_ && !selLongDone_ && nowMs - selPressMs_ >= cfg::LONG_PRESS_MS) {
        selLongDone_ = true;
        showMenu();
        last_ = in;
        return;
    }
    if (!in.select && last_.select && selArmed_) {
        selArmed_ = false;
        if (!selLongDone_) {
            if (game_->isOver()) newGame(type_);
            else game_->togglePlayPause();
            last_ = in;
            return;
        }
    }

    // --- fin de partie : WAKEUP = rejouer ---
    if (game_->isOver()) {
        if (pressed(&platform::InputState::button)) newGame(type_);
        last_ = in;
        return;
    }
    if (game_->isPause()) {  // pas de commande en pause
        last_ = in;
        return;
    }

    if (in.left) game_->moveLeft();
    else if (in.right) game_->moveRight();
    else if (in.up) game_->moveUp();
    else if (in.down) game_->moveDown();
    if (in.button) game_->action();  // tir (le jeu impose un délai entre deux tirs)

    last_ = in;
}
