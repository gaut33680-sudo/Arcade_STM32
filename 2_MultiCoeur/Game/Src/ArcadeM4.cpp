#include "ArcadeM4.hpp"
#include "Config.hpp"
#include "Ipc.hpp"
#include "Platform.hpp"

bool ArcadeM4::init() {
    ipc::init();
    platform::inputInit();
    nextInputMs_ = platform::millis();
    controller_.showMenu();
    publish();  // première Scene : le menu
    return true;
}

void ArcadeM4::step(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - nextInputMs_) >= 0) {  // ex-KeyListener / boutons Swing
        nextInputMs_ = nowMs + cfg::INPUT_MS;
        controller_.poll(nowMs);
    }
    if (Game* g = controller_.game()) g->step(nowMs);  // ex-threads du jeu

    if (view_.needsPublish()) publish();  // ex-repaint() : on prévient le M7 au lieu de dessiner
    platform::heartbeat(nowMs);           // LED bleue : le M4 tourne
}

// Photo prise hors verrou (le M7 peut dessiner pendant ce temps), puis copie rapide sous verrou.
void ArcadeM4::publish() {
    view_.publish(scene_);
    ipc::lock();
    SharedScene& shared = ipc::shared();
    shared.scene = scene_;
    if (++shared.version == 0) shared.version = 1;  // 0 est réservé à « aucune scène »
    ipc::unlock();
    ++published_;
}
