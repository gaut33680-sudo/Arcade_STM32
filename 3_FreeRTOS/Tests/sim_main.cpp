// Tests sur PC de la version FreeRTOS d'Arcade, avec le VRAI noyau FreeRTOS (port POSIX) :
// mêmes tâches, mêmes priorités, même verrou que sur la carte, en temps réel.
//   make -C Tests -f tests.mk run      (environ 40 s ; captures d'écran dans Tests/out/)
//
// Le test lui-même est une tâche FreeRTOS (la plus prioritaire). Il appuie sur les boutons
// simulés, puis prend le verrou du modèle pour vérifier l'état des jeux (comme les autres tâches).
#include <cstdio>
#include <cstdlib>

#include "Arcade.hpp"
#include "Config.hpp"
#include "HostPlatform.hpp"
#include "PacmanGame.hpp"
#include "Pong.hpp"
#include "Spaceinvaders.hpp"

#include "FreeRTOS.h"
#include "task.h"

namespace {

int g_checks = 0, g_failures = 0;
void check(bool ok, const char* msg) {
    ++g_checks;
    if (!ok) ++g_failures;
    std::printf("  %s  %s\n", ok ? "ok   " : "ECHEC", msg);
}

Arcade g_arcade;
using In = platform::InputState;

void sleepMs(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void press(bool In::*field, uint32_t ms = 100) {
    In in{};
    in.*field = true;
    host::setInput(in);
    sleepMs(ms);
    host::setInput(In{});
    sleepMs(120);
}

Game* game() { return g_arcade.controller().game(); }  // à appeler verrou pris

GameState state() {
    Synchronized lock;
    return game() != nullptr ? game()->getState() : GameState::Ready;
}

bool onMenu() {
    Synchronized lock;
    return game() == nullptr && g_arcade.view().isMenu();
}

// Tâches existantes : « joystick », « dessin », « test » et « IDLE », plus celles de la partie
unsigned taskCount() { return static_cast<unsigned>(uxTaskGetNumberOfTasks()); }

void backToMenu() {
    press(&In::select, cfg::LONG_PRESS_MS + 200);
}

// BFS : première direction vers la gomme la plus proche, en évitant les fantômes
void pacmanDirection(const PacmanGame& g, int& outDx, int& outDy) {
    const Maze& m = g.getMaze();
    const Pacman& p = g.getPacman();
    outDx = outDy = 0;
    if (p.getX() % Maze::TILE != 0 || p.getY() % Maze::TILE != 0) return;
    const int c0 = p.getX() / Maze::TILE, r0 = p.getY() / Maze::TILE;
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int prev[Maze::ROWS][Maze::COLS];
    for (auto& row : prev)
        for (int& v : row) v = -2;
    int qc[Maze::ROWS * Maze::COLS], qr[Maze::ROWS * Maze::COLS], head = 0, tail = 0;
    auto blocked = [&](int c, int r) {
        for (const Ghost* gh : g.getEnemies().getList()) {
            const int gc = (gh->getX() + Maze::TILE / 2) / Maze::TILE, gr = (gh->getY() + Maze::TILE / 2) / Maze::TILE;
            if (std::abs(gc - c) + std::abs(gr - r) <= 2) return true;
        }
        return false;
    };
    qc[tail] = c0; qr[tail] = r0; ++tail;
    prev[r0][c0] = -1;
    while (head < tail) {
        const int c = qc[head], r = qr[head]; ++head;
        if ((c != c0 || r != r0) && m.hasPellet(c, r)) {
            int cc = c, rr = r;
            for (;;) {
                const int d = prev[rr][cc];
                const int pc = cc - D[d][0], pr = rr - D[d][1];
                if (pc == c0 && pr == r0) { outDx = D[d][0]; outDy = D[d][1]; return; }
                cc = pc; rr = pr;
            }
        }
        for (int d = 0; d < 4; ++d) {
            if (!m.canEnter(c, r, D[d][0], D[d][1])) continue;
            const int nc = c + D[d][0], nr = r + D[d][1];
            if (prev[nr][nc] != -2 || blocked(nc, nr)) continue;
            prev[nr][nc] = d;
            qc[tail] = nc; qr[tail] = nr; ++tail;
        }
    }
}


// ------------------------------------------------------------------------------------------
void testMenu() {
    std::printf("[Menu]\n");
    sleepMs(200);
    check(onMenu(), "démarrage sur le menu");
    check(taskCount() == 4, "4 tâches : joystick, dessin, test, IDLE");
    press(&In::down);
    {
        Synchronized lock;
        check(g_arcade.view().getTypeGame() == TypeGame::SpaceInvaders, "bas -> Space Invaders");
    }
    host::savePPM("out/1_menu.ppm");
    press(&In::up);
}

void testPong() {
    std::printf("[Pong]\n");
    press(&In::select);
    check(state() == GameState::Ready, "SEL -> Pong lancé (READY)");
    check(taskCount() == 5, "+1 tâche : la boucle du jeu");
    sleepMs(1400);
    check(state() == GameState::Play, "READY -> PLAY (1,2 s plus tard)");

    press(&In::select);
    int x1, y1, x2, y2;
    {
        Synchronized lock;
        const Pong* p = static_cast<Pong*>(game());
        x1 = p->getBall().getX(); y1 = p->getBall().getY();
    }
    sleepMs(300);
    {
        Synchronized lock;
        const Pong* p = static_cast<Pong*>(game());
        x2 = p->getBall().getX(); y2 = p->getBall().getY();
        check(p->isPause() && x1 == x2 && y1 == y2, "SEL court -> PAUSE : la balle ne bouge plus");
    }
    host::savePPM("out/3_pause.ppm");
    press(&In::select);
    check(state() == GameState::Play, "SEL court -> reprise");

    // Pilote automatique : la raquette suit la balle jusqu'aux 5 rebonds
    bool saved = false;
    for (int t = 0; t < 60000; t += 5) {
        In in{};
        bool over;
        int score;
        {
            Synchronized lock;
            const Pong* p = static_cast<Pong*>(game());
            const int ball = p->getBall().getX() + p->getBall().sizeX() / 2;
            const int pad = p->getPaddle().getX() + p->getPaddle().sizeX() / 2;
            in.left = ball < pad - 8;
            in.right = ball > pad + 8;
            over = p->isOver();
            score = p->getScore();
        }
        if (over) break;
        host::setInput(in);
        if (!saved && score == 3) {
            saved = true;
            host::savePPM("out/2_pong.ppm");
        }
        sleepMs(5);
    }
    host::setInput(In{});
    {
        Synchronized lock;
        check(game()->isWin() && game()->getScore() == 5, "Pong : 5 rebonds -> YOU WIN");
    }
    sleepMs(50);
    host::savePPM("out/4_pong_win.ppm");
    backToMenu();
    check(onMenu(), "SEL long -> menu");
    check(taskCount() == 4, "retour au menu : la tâche du jeu a été supprimée");
}

int aliveSI(const Spaceinvaders& s) {
    int n = 1 + s.getEnemies().getList().size();
    for (const Bullet* b : s.getBullets()) {
        if (b->isAlive()) ++n;
    }
    return n;
}

void testSpaceInvaders() {
    std::printf("[Space Invaders]\n");
    press(&In::down);
    press(&In::button);  // WAKEUP lance aussi
    check(state() == GameState::Ready, "WAKEUP -> Space Invaders lancé");
    check(taskCount() == 7, "+3 tâches : jeu, envahisseurs, missiles");
    sleepMs(1400);
    check(state() == GameState::Play, "READY -> PLAY");

    bool consistent = true, saved = false;
    int score = 0;
    for (int t = 0; t < 10000; t += 5) {
        In in{};
        {
            Synchronized lock;
            const Spaceinvaders* s = static_cast<Spaceinvaders*>(game());
            if (s->isOver()) break;
            const Sprite& ship = s->getSprite();
            const int sc = ship.getX() + ship.sizeX() / 2;
            int target = sc, lowest = -1;
            for (const Entity* e : s->getEnemies().getList()) {
                if (e->getY() > lowest) { lowest = e->getY(); target = e->getX() + e->sizeX() / 2; }
            }
            in.left = target < sc - 6;
            in.right = target > sc + 6;
            in.button = true;
            if (g_arcade.view().displayedCount() != aliveSI(*s)) consistent = false;
            score = s->getScore();
            if (!saved && score >= 30 && s->getBullets().size() >= 2) {
                saved = true;
                host::savePPM("out/5_space_invaders.ppm");
            }
        }
        host::setInput(in);
        sleepMs(5);
    }
    host::setInput(In{});
    std::printf("  score après 10 s de pilote automatique : %d\n", score);
    check(score > 0, "des envahisseurs sont abattus (tâches jeu + missiles + envahisseurs)");
    check(consistent, "la vue reste synchronisée avec le modèle");
    backToMenu();
    check(onMenu() && taskCount() == 4, "retour au menu : les 3 tâches ont été supprimées");
}

void testPacman() {
    std::printf("[Pacman]\n");
    press(&In::down);  // le menu est resté sur Space Invaders
    press(&In::select);
    check(state() == GameState::Ready, "SEL -> Pacman lancé");
    check(taskCount() == 6, "+2 tâches : jeu, fantômes");
    int gx0, gy0;
    {
        Synchronized lock;
        const PacmanGame* pm = static_cast<PacmanGame*>(game());
        gx0 = pm->getEnemies().getList()[0]->getX();
        gy0 = pm->getEnemies().getList()[0]->getY();
    }
    sleepMs(1400);
    bool saved = false, ghostMoved = false;
    int score = 0;
    for (int t = 0; t < 10000; t += 4) {
        In in{};
        {
            Synchronized lock;
            const PacmanGame* pm = static_cast<PacmanGame*>(game());
            if (pm->isOver()) break;
            int dx = 0, dy = 0;
            pacmanDirection(*pm, dx, dy);
            in.right = dx > 0;
            in.left = dx < 0;
            in.down = dy > 0;
            in.up = dy < 0;
            score = pm->getScore();
            const Ghost* g = pm->getEnemies().getList()[0];
            if (g->getX() != gx0 || g->getY() != gy0) ghostMoved = true;
            if (!saved && score >= 300) {
                saved = true;
                host::savePPM("out/6_pacman.ppm");
            }
        }
        if (in.left || in.right || in.up || in.down) host::setInput(in);
        sleepMs(4);
    }
    host::setInput(In{});
    std::printf("  score après 10 s de pilote automatique : %d\n", score);
    check(score > 0, "des gommes sont mangées");
    check(ghostMoved, "les fantômes bougent (leur propre tâche)");
    backToMenu();
    check(onMenu() && taskCount() == 4, "retour au menu : les 2 tâches ont été supprimées");
}

// La tâche de test, la plus prioritaire
StaticTask_t g_testTcb;
StackType_t g_testStack[64 * 1024];

void testTask(void*) {
    testMenu();
    testPong();
    testSpaceInvaders();
    testPacman();
    std::printf("[FreeRTOS]\n  %u images dessinées par la tâche « dessin »\n",
                static_cast<unsigned>(g_arcade.framesRendered()));
    check(g_arcade.framesRendered() > 100, "la tâche de dessin a tourné");
    std::printf("\n%d vérifications, %d échec(s)\n", g_checks, g_failures);
    std::fflush(stdout);
    std::exit(g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}

}  // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (!g_arcade.init()) return EXIT_FAILURE;
    g_arcade.start();
    xTaskCreateStatic(testTask, "test", sizeof(g_testStack) / sizeof(StackType_t), nullptr, 4, g_testStack, &g_testTcb);
    vTaskStartScheduler();  // ne revient pas : le test se termine par exit()
    return EXIT_FAILURE;
}
