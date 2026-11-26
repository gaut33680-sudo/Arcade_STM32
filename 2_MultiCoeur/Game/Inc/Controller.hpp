#pragma once
#include <cstdint>
#include "Game.hpp"
#include "GameFactory.hpp"
#include "Platform.hpp"
#include "TypeGame.hpp"
#include "View.hpp"

// Controller.java : contrôleur du MVC - COMMUN aux 3 jeux. Il ne connaît que Game (abstrait) :
// le joystick est traduit en appels génériques moveXxx() / action(), chaque jeu les interprète.
//
//   Clavier / boutons Java              Carte
//   liste déroulante + "Play"           menu : joystick haut/bas, puis SEL ou WAKEUP
//   flèches / ZQSD                      joystick
//   ESPACE (action : tir)               WAKEUP (maintenu = tir répété)
//   P (pause)                           appui court sur SEL
//   Entrée (rejouer en fin de partie)   SEL ou WAKEUP
//   changer de jeu dans la liste        appui long sur SEL (retour au menu)
class Controller {
public:
    explicit Controller(View& view) : view_(view) {}

    void showMenu();
    void poll(uint32_t nowMs);  // appelée toutes les INPUT_MS
    Game* game() { return game_; }  // nullptr au menu

private:
    void newGame(TypeGame type, uint32_t nowMs);
    void stopCurrent();

    View& view_;
    GameFactory factory_;
    Game* game_ = nullptr;
    TypeGame type_ = TypeGame::Pong;

    platform::InputState last_{};
    uint32_t selPressMs_ = 0;
    bool selArmed_ = false;      // SEL appuyé pendant la partie (et pas au menu)
    bool selLongDone_ = false;
};
