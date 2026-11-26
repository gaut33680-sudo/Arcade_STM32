// Plateforme simulée sur PC : même interface que la carte, sans matériel.
// Permet de tester toute la logique du jeu et le rendu avant de flasher la carte.
#include <cstdio>

#include "Config.hpp"
#include "HostPlatform.hpp"

namespace {
uint32_t g_buffers[2][cfg::SCREEN_W * cfg::SCREEN_H];
int g_front = 0;
}  // namespace

namespace host {

uint32_t nowMs = 0;
platform::InputState input{};

const uint32_t* frontBuffer() { return g_buffers[g_front]; }

bool savePPM(const char* path) {
    FILE* f = std::fopen(path, "wb");
    if (f == nullptr) return false;
    std::fprintf(f, "P6\n%d %d\n255\n", cfg::SCREEN_W, cfg::SCREEN_H);
    for (uint32_t px : g_buffers[g_front]) {
        const unsigned char rgb[3] = {static_cast<unsigned char>(px >> 16),
                                      static_cast<unsigned char>(px >> 8),
                                      static_cast<unsigned char>(px)};
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
    return true;
}

}  // namespace host

namespace platform {

uint32_t millis() { return host::nowMs; }

void inputInit() {}
InputState inputRead() { return host::input; }

bool displayInit() { return true; }
int displayWidth() { return cfg::SCREEN_W; }
int displayHeight() { return cfg::SCREEN_H; }
uint32_t* displayBeginFrame() { return g_buffers[1 - g_front]; }
void displayEndFrame() { g_front = 1 - g_front; }
Canvas::ClearFn displayClearFunction() { return nullptr; }

}  // namespace platform
