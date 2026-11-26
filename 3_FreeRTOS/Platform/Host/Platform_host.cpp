// Plateforme simulée sur PC, sous le vrai FreeRTOS (port POSIX).
// Attention : dans une tâche FreeRTOS sur PC, pas de std::mutex (FreeRTOS pourrait changer de
// tâche pendant qu'il est pris et tout bloquer) ; on utilise les sections critiques de FreeRTOS.
#include <cstdio>

#include "Config.hpp"
#include "HostPlatform.hpp"

#include "FreeRTOS.h"
#include "task.h"

namespace {
uint32_t g_buffers[2][cfg::SCREEN_W * cfg::SCREEN_H];
int g_front = 0;
platform::InputState g_input{};
}  // namespace

namespace host {

void setInput(const platform::InputState& s) {
    taskENTER_CRITICAL();
    g_input = s;
    taskEXIT_CRITICAL();
}

bool savePPM(const char* path) {
    vTaskSuspendAll();  // l'image ne doit pas changer pendant qu'on l'enregistre
    FILE* f = std::fopen(path, "wb");
    if (f != nullptr) {
        std::fprintf(f, "P6\n%d %d\n255\n", cfg::SCREEN_W, cfg::SCREEN_H);
        for (uint32_t px : g_buffers[g_front]) {
            const unsigned char rgb[3] = {static_cast<unsigned char>(px >> 16), static_cast<unsigned char>(px >> 8),
                                          static_cast<unsigned char>(px)};
            std::fwrite(rgb, 1, 3, f);
        }
        std::fclose(f);
    }
    xTaskResumeAll();
    return f != nullptr;
}

}  // namespace host

namespace platform {

uint32_t millis() { return static_cast<uint32_t>(xTaskGetTickCount()); }  // 1 tick = 1 ms

void inputInit() {}
InputState inputRead() {
    taskENTER_CRITICAL();
    const InputState s = g_input;
    taskEXIT_CRITICAL();
    return s;
}

bool displayInit() { return true; }
int displayWidth() { return cfg::SCREEN_W; }
int displayHeight() { return cfg::SCREEN_H; }
uint32_t* displayBeginFrame() { return g_buffers[1 - g_front]; }
void displayEndFrame() {
    taskENTER_CRITICAL();
    g_front = 1 - g_front;
    taskEXIT_CRITICAL();
}
Canvas::ClearFn displayClearFunction() { return nullptr; }

}  // namespace platform
