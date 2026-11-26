#include "Arcade.hpp"
#include "Config.hpp"
#include "Platform.hpp"

bool Arcade::init() {
    if (!platform::displayInit()) return false;
    if (platform::displayWidth() != cfg::SCREEN_W || platform::displayHeight() != cfg::SCREEN_H) return false;
    platform::inputInit();
    ModelLock::init();
    controller_.showMenu();
    return true;
}

void Arcade::start() {
    input_.startTask("joystick", cfg::PRIO_INPUT);
    render_.startTask("dessin", cfg::PRIO_RENDER);
}

// Toutes les 33 ms : lire le joystick et appeler le contrôleur, verrou pris (le contrôleur peut
// créer ou détruire une partie, donc ses tâches : personne d'autre ne doit toucher au jeu).
void Arcade::InputTask::run() {
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        sleepUntil(wake, cfg::INPUT_MS);
        Synchronized lock;
        controller_.poll(platform::millis());
    }
}

// Toutes les 16 ms : si quelque chose a changé, photo de la vue (sous verrou, très court),
// puis dessin de la photo (hors verrou, plus long) pendant que le jeu continue.
void Arcade::RenderTask::run() {
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        sleepUntil(wake, cfg::FRAME_MS);
        bool fresh = false;
        {
            Synchronized lock;
            if (view_.needsPublish()) {
                view_.publish(scene_);
                fresh = true;
            }
        }
        if (!fresh) continue;
        Canvas canvas(platform::displayBeginFrame(), platform::displayWidth(), platform::displayHeight(),
                      platform::displayClearFunction());
        renderer_.render(scene_, canvas);
        platform::displayEndFrame();
        ++frames_;
    }
}
