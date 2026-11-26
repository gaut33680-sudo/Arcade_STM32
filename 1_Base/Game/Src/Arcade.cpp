#include "Arcade.hpp"
#include "Config.hpp"
#include "Platform.hpp"

bool Arcade::init() {
    if (!platform::displayInit()) return false;
    if (platform::displayWidth() != cfg::SCREEN_W || platform::displayHeight() != cfg::SCREEN_H) return false;
    platform::inputInit();
    const uint32_t nowMs = platform::millis();
    nextInputMs_ = nowMs;
    nextFrameMs_ = nowMs;
    controller_.showMenu();
    return true;
}

void Arcade::step(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - nextInputMs_) >= 0) {  // ex-KeyListener / boutons Swing
        nextInputMs_ = nowMs + cfg::INPUT_MS;
        controller_.poll(nowMs);
    }
    if (Game* g = controller_.game()) g->step(nowMs);         // ex-threads du jeu

    if (static_cast<int32_t>(nowMs - nextFrameMs_) >= 0) {  // ex-repaint() Swing
        nextFrameMs_ = nowMs + cfg::FRAME_MS;
        if (view_.needsRedraw()) {
            Canvas canvas(platform::displayBeginFrame(), platform::displayWidth(), platform::displayHeight(),
                          platform::displayClearFunction());
            view_.render(canvas);
            platform::displayEndFrame();
            ++frames_;
        }
    }
}
