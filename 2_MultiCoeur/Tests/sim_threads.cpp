// Test de la version DOUBLE CŒUR avec de VRAIS threads, compilé avec ThreadSanitizer :
//   make -C Tests -f tests.mk threads
//
// Un thread joue le rôle du Cortex-M4 (le jeu), un autre celui du Cortex-M7 (l'affichage).
// Ils tournent vraiment en même temps et ne partagent que la Scene, protégée par ipc::lock()
// (un std::mutex sur PC, le sémaphore matériel HSEM sur la carte). ThreadSanitizer signale
// toute donnée lue et écrite en même temps par les deux threads sans protection.
//
// Deux phases :
//   1. chasse aux courses : le M7 ne fait que recevoir les Scenes, sans dessiner. Le dessin
//      écrit 384 000 pixels par image et saturerait ThreadSanitizer, qui ne garde qu'un
//      historique limité des accès (il ne verrait plus rien ensuite) ; or le seul endroit où
//      les deux cœurs peuvent se gêner, c'est justement la Scene partagée ;
//   2. fonctionnelle : le M7 dessine vraiment (tout s'affiche ? capture d'écran).
//
// Démonstration : ARCADE_SANS_VERROU=1 ./sim_threads  -> lock()/unlock() ne font plus rien,
// et ThreadSanitizer détecte la « course » sur la Scene pendant la phase 1.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include "App.h"
#include "ArcadeM4.hpp"
#include "ArcadeM7.hpp"
#include "Config.hpp"
#include "HostPlatform.hpp"
#include "Ipc.hpp"

namespace {

using Clock = std::chrono::steady_clock;
using In = platform::InputState;

ArcadeM4 g_m4;
ArcadeM7 g_m7;
std::atomic<bool> g_running{true};
std::atomic<bool> g_drawing{false};  // phase 1 : le M7 ne fait que recevoir ; phase 2 : il dessine
const Clock::time_point g_t0 = Clock::now();

uint32_t realMs() {
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - g_t0).count());
}

void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

void hold(bool In::*field, int ms) {  // appui sur un bouton pendant ms millisecondes
    In in{};
    in.*field = true;
    host::setInput(in);
    sleepMs(ms);
    host::setInput(In{});
    sleepMs(120);
}

// Le « joueur » : il ne regarde pas le jeu (ce serait lire la mémoire du M4 depuis un 3e
// thread), il appuie au hasard pendant un moment.
void play(int ms, bool fire) {
    for (int t = 0; t < ms; t += 100) {
        In in{};
        const int r = std::rand() % 4;
        in.left = (r == 0);
        in.right = (r == 1);
        in.up = (r == 2);
        in.down = (r == 3);
        in.button = fire;
        host::setInput(in);
        sleepMs(100);
    }
    host::setInput(In{});
}

}  // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const bool noLock = std::getenv("ARCADE_SANS_VERROU") != nullptr;
    std::printf("Test double cœur avec 2 threads%s\n", noLock ? " (SANS VERROU : course attendue)" : "");

    Arcade_SharedInit();
    if (!g_m7.init()) return EXIT_FAILURE;

    std::thread m7([] {  // « Cortex-M7 » : affichage
        while (g_running) {
            if (g_drawing) {
                g_m7.step(realMs());
            } else {
                g_m7.receive();
                sleepMs(1);
            }
        }
    });
    sleepMs(50);  // comme sur la carte : le M4 démarre après le M7
    std::thread m4([] {  // « Cortex-M4 » : jeu
        g_m4.init();
        while (g_running) {
            g_m4.step(realMs());
            sleepMs(1);  // sur la carte, le M4 tourne sans pause ; ici on lui laisse respirer
        }
    });

    sleepMs(300);
    std::printf("  phase 1 : le M7 ne fait que recevoir les scènes (chasse aux courses)\n");
    hold(&In::select, 100);  // menu -> Pong
    play(1500, false);
    hold(&In::select, cfg::LONG_PRESS_MS + 200);  // retour au menu
    hold(&In::down, 100);
    hold(&In::button, 100);  // Space Invaders
    play(1500, true);
    hold(&In::select, cfg::LONG_PRESS_MS + 200);
    hold(&In::down, 100);
    hold(&In::select, 100);  // Pacman
    play(1500, false);

    std::printf("  phase 2 : le M7 dessine\n");
    g_drawing = true;
    hold(&In::select, cfg::LONG_PRESS_MS + 200);  // menu
    hold(&In::up, 100);
    hold(&In::button, 100);  // Space Invaders
    play(2500, true);

    g_running = false;
    m4.join();
    m7.join();
    g_m7.step(realMs() + 1000);  // dernière image : le M7 rattrape la dernière Scene

    const uint32_t published = g_m4.scenesPublished(), frames = g_m7.framesRendered();
    std::printf("  %u scènes publiées par le M4, %u images dessinées par le M7, %u clignotements de LED\n",
                static_cast<unsigned>(published), static_cast<unsigned>(frames), static_cast<unsigned>(host::heartbeats()));
    host::savePPM("out/8_threads.ppm");

    int failures = 0;
    auto check = [&](bool ok, const char* msg) {
        std::printf("  %s  %s\n", ok ? "ok   " : "ECHEC", msg);
        if (!ok) ++failures;
    };
    check(published > 100, "le M4 publie des scènes en continu");
    check(frames > 100, "le M7 dessine en continu");
    check(frames <= published + 1, "le M7 ne dessine que les nouvelles scènes");
    check(g_m7.lastVersion() == ipc::shared().version, "la dernière scène est bien arrivée au M7");
    check(g_m4.controller().game() != nullptr && ipc::shared().scene.spriteCount >= 1, "la partie de Space Invaders est reçue");
#if defined(__SANITIZE_THREAD__)
    constexpr bool tsan = true;
#elif defined(__has_feature)
    constexpr bool tsan = __has_feature(thread_sanitizer);
#else
    constexpr bool tsan = false;
#endif
    std::printf("%s\n", failures != 0 ? "Des vérifications ont échoué."
                        : tsan ? "Tout est bon (et aucune alerte de ThreadSanitizer ci-dessus)."
                               : "Tout est bon (test lancé sans ThreadSanitizer).");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
