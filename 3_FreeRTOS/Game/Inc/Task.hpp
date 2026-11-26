#pragma once
#include <cstdint>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

// Task : une tâche FreeRTOS, l'équivalent de java.lang.Thread.
//
//   Java                                   FreeRTOS (cette classe)
//   class X implements Runnable            class X : public Task
//   public void run() { while (...) }      void run() override { for (;;) }
//   new Thread(x).start()                  x.startTask("nom", priorité)   -> xTaskCreateStatic
//   Thread.sleep(period)                   sleepUntil(reveil, period)      -> vTaskDelayUntil
//   alive = false (le thread se termine)   x.stopTask()                    -> vTaskDelete
//
// La pile et le descripteur de la tâche sont DANS l'objet : aucune allocation dynamique.
// Quand un jeu est détruit (retour au menu), ses tâches disparaissent avec lui.
class Task {
public:
    static constexpr uint32_t STACK_WORDS = 768;  // pile de chaque tâche (3 Ko sur la carte)

    void startTask(const char* name, UBaseType_t priority);
    void stopTask();  // supprime la tâche ; à appeler depuis une AUTRE tâche
    bool isRunning() const { return handle_ != nullptr; }

    Task(const Task&) = delete;
    Task& operator=(const Task&) = delete;

protected:
    Task() = default;
    ~Task() { stopTask(); }

    virtual void run() = 0;  // la boucle de la tâche : ne doit jamais se terminer

    // ≈ Thread.sleep(periodMs), mais sans dérive : la tâche se réveille exactement toutes les
    // periodMs, même si son travail prend un peu de temps (vTaskDelayUntil).
    static void sleepUntil(TickType_t& lastWake, uint32_t periodMs) {
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(periodMs));
    }

private:
    static void entry(void* self);

    TaskHandle_t handle_ = nullptr;
    StaticTask_t tcb_{};
    StackType_t stack_[STACK_WORDS]{};
};

// Le verrou du modèle : l'équivalent de synchronized (game.getLock()) en Java.
// Toutes les tâches qui touchent au jeu, à la vue ou au contrôleur le prennent d'abord.
// C'est un mutex FreeRTOS, avec héritage de priorité : si la tâche de dessin (priorité 1) tient
// le verrou dont a besoin la tâche du joystick (priorité 3), elle passe temporairement en
// priorité 3 pour le rendre au plus vite.
class ModelLock {
public:
    static void init();  // à appeler une fois, avant de créer les tâches
    static void take();
    static void give();
};

// Usage : { Synchronized lock; ... }  — le verrou est rendu automatiquement à la sortie du bloc,
// comme à la fin d'un bloc synchronized Java (même en cas de return ou de continue).
class Synchronized {
public:
    Synchronized() { ModelLock::take(); }
    ~Synchronized() { ModelLock::give(); }
    Synchronized(const Synchronized&) = delete;
    Synchronized& operator=(const Synchronized&) = delete;
};
