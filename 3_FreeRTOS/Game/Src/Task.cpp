#include "Task.hpp"

void Task::entry(void* self) {
    static_cast<Task*>(self)->run();
    for (;;) vTaskSuspend(nullptr);  // run() ne doit pas se terminer ; par sécurité, on s'endort
}

void Task::startTask(const char* name, UBaseType_t priority) {
    if (handle_ != nullptr) return;
    handle_ = xTaskCreateStatic(&Task::entry, name, STACK_WORDS, this, priority, stack_, &tcb_);
}

void Task::stopTask() {
    if (handle_ == nullptr) return;
    TaskHandle_t h = handle_;
    handle_ = nullptr;
    vTaskDelete(h);  // la mémoire (pile, descripteur) est dans l'objet : rien à libérer
}

namespace {
StaticSemaphore_t g_lockBuffer;
SemaphoreHandle_t g_lock = nullptr;
}  // namespace

void ModelLock::init() {
    if (g_lock == nullptr) g_lock = xSemaphoreCreateMutexStatic(&g_lockBuffer);
}
void ModelLock::take() { xSemaphoreTake(g_lock, portMAX_DELAY); }
void ModelLock::give() { xSemaphoreGive(g_lock); }
