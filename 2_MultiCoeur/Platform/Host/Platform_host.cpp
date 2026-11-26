// Plateforme simulée sur PC : même interface que la carte, sans matériel.
// Permet de tester toute la logique du jeu et le rendu avant de flasher la carte.
// Version double cœur : les fonctions « M4 » (entrées) et « M7 » (écran) sont toutes ici.
#include <atomic>
#include <cstdio>
#include <mutex>

#include "Config.hpp"
#include "HostPlatform.hpp"

namespace {
uint32_t g_buffers[2][cfg::SCREEN_W * cfg::SCREEN_H];
int g_front = 0;
std::mutex g_inputMutex;
platform::InputState g_input{};
std::atomic<uint32_t> g_heartbeats{0};
uint32_t g_nextBlinkMs = 0;
}  // namespace

namespace host {

uint32_t nowMs = 0;

void setInput(const platform::InputState& s) {
    std::lock_guard<std::mutex> guard(g_inputMutex);
    g_input = s;
}

uint32_t heartbeats() { return g_heartbeats.load(); }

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

// --- « Cortex-M4 » ---
void inputInit() {}
InputState inputRead() {
    std::lock_guard<std::mutex> guard(g_inputMutex);
    return g_input;
}
void heartbeat(uint32_t nowMs) {
    if (static_cast<int32_t>(nowMs - g_nextBlinkMs) < 0) return;
    g_nextBlinkMs = nowMs + 500u;
    ++g_heartbeats;
}

// --- « Cortex-M7 » ---
bool displayInit() { return true; }
int displayWidth() { return cfg::SCREEN_W; }
int displayHeight() { return cfg::SCREEN_H; }
uint32_t* displayBeginFrame() { return g_buffers[1 - g_front]; }
void displayEndFrame() { g_front = 1 - g_front; }
Canvas::ClearFn displayClearFunction() { return nullptr; }

}  // namespace platform
