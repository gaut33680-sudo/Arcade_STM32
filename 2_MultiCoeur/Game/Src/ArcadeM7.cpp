#include "ArcadeM7.hpp"
#include "Config.hpp"
#include "Ipc.hpp"
#include "Platform.hpp"

bool ArcadeM7::init() {
    ipc::init();
    if (!platform::displayInit()) return false;
    if (platform::displayWidth() != cfg::SCREEN_W || platform::displayHeight() != cfg::SCREEN_H) return false;
    nextFrameMs_ = platform::millis();
    return true;
}

void ArcadeM7::step(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - nextFrameMs_) < 0) return;  // ex-repaint() : ~60 images/s maximum
    nextFrameMs_ = nowMs + cfg::FRAME_MS;

    // 1. Sous verrou : récupérer la dernière Scene ; 2. hors verrou : la dessiner (c'est long),
    //    pendant que le M4 continue de jouer.
    if (receive()) draw(false);
    else if (lastVersion_ == 0 && !waitingShown_) draw(true);  // le M4 n'a encore rien envoyé
}

// Sous verrou, le strict minimum : regarder la version et, si elle est nouvelle, copier la Scene.
bool ArcadeM7::receive() {
    bool fresh = false;
    ipc::lock();
    const SharedScene& shared = ipc::shared();
    if (shared.version != lastVersion_) {
        scene_ = shared.scene;
        lastVersion_ = shared.version;
        fresh = true;
    }
    ipc::unlock();
    return fresh;
}

void ArcadeM7::draw(bool waiting) {
    Canvas canvas(platform::displayBeginFrame(), platform::displayWidth(), platform::displayHeight(),
                  platform::displayClearFunction());
    if (waiting) {
        renderer_.renderWaiting(canvas);
        waitingShown_ = true;
    } else {
        renderer_.render(scene_, canvas);
    }
    platform::displayEndFrame();
    ++frames_;
}
