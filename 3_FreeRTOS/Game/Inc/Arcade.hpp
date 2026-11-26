#pragma once
#include <cstdint>
#include "Controller.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "Task.hpp"
#include "View.hpp"

// Arcade : tout le programme, version FreeRTOS. Main.java + les deux tâches permanentes.
//
//   tâche          priorité  période  rôle                                 ex-Java
//   « joystick »   3         33 ms    lit le joystick, appelle le contrôleur  KeyListener
//   « jeu »        2         10-36 ms boucle du jeu (créée par chaque partie)  thread game-loop
//   « ennemis »    2         variable bloc d'envahisseurs / fantômes           thread Enemies
//   « missiles »   2         10 ms    missiles de Space Invaders               threads Bullet
//   « dessin »     1         16 ms    photo de la vue puis dessin              repaint() de Swing
//   « IDLE »       0         -        tâche de FreeRTOS quand rien n'est prêt
class Arcade {
public:
    Arcade() : controller_(view_), input_(controller_), render_(view_) {}

    bool init();   // écran, entrées, verrou, menu (avant le démarrage de FreeRTOS)
    void start();  // crée les tâches permanentes ; vTaskStartScheduler() les lancera

    Controller& controller() { return controller_; }
    const View& view() const { return view_; }
    uint32_t framesRendered() const { return render_.frames(); }

private:
    class InputTask final : public Task {  // ex-KeyListener
    public:
        explicit InputTask(Controller& c) : controller_(c) {}

    private:
        void run() override;
        Controller& controller_;
    };

    class RenderTask final : public Task {  // ex-repaint()
    public:
        explicit RenderTask(View& v) : view_(v) {}
        uint32_t frames() const { return frames_; }

    private:
        void run() override;
        View& view_;
        Renderer renderer_;
        Scene scene_{};  // la photo, prise sous verrou, dessinée hors verrou
        uint32_t frames_ = 0;
    };

    View view_;  // construite AVANT le contrôleur
    Controller controller_;
    InputTask input_;
    RenderTask render_;
};
