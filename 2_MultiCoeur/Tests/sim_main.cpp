// Tests sur PC de la version DOUBLE CŒUR d'Arcade (menu + Pong + Space Invaders + Pacman).
//   make -C Tests -f tests.mk run      -> captures d'écran dans Tests/out/
//
// Test « séquentiel » : à chaque milliseconde simulée, on fait tourner le programme du M4
// (ArcadeM4::step) puis celui du M7 (ArcadeM7::step). Les deux ne communiquent que par la
// Scene partagée (ipc::shared), exactement comme sur la carte. Le test avec de vrais threads
// est dans sim_threads.cpp.
#include <cstdio>
#include <cstdlib>

#include "App.h"
#include "ArcadeM4.hpp"
#include "ArcadeM7.hpp"
#include "Ipc.hpp"
#include "Config.hpp"
#include "HostPlatform.hpp"

namespace {

int g_checks = 0, g_failures = 0;
#define CHECK(cond, msg)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(cond)) {                                                      \
            ++g_failures;                                                   \
            std::printf("  ECHEC  %s  (%s:%d)\n", msg, __FILE__, __LINE__); \
        }                                                                   \
    } while (0)

// Les deux « cœurs », avec la même interface que l'ancienne classe Arcade pour les tests.
struct DualCore {
    ArcadeM4 m4;
    ArcadeM7 m7;
    void step(uint32_t nowMs) {
        m4.step(nowMs);  // cœur du jeu
        m7.step(nowMs);  // cœur de l'affichage
    }
    Controller& controller() { return m4.controller(); }
    const View& view() const { return m4.view(); }
} g_arcade;

using In = platform::InputState;
In g_in{};  // état du joystick simulé, transmis à chaque milliseconde

void runMs(uint32_t ms) {
    for (uint32_t i = 0; i < ms; ++i) {
        host::setInput(g_in);
        ++host::nowMs;
        g_arcade.step(host::nowMs);
    }
}

void press(bool In::*field, uint32_t ms = 80) {
    g_in = {};
    g_in.*field = true;
    runMs(ms);
    g_in = {};
    runMs(80);
}

// Ce que le M7 a reçu correspond-il à ce que la vue du M4 affiche ?
bool sceneMatchesView() {
    const Scene& sc = ipc::shared().scene;
    return g_arcade.m7.lastVersion() == ipc::shared().version && sc.spriteCount == g_arcade.view().displayedCount() &&
           (sc.menu != 0) == g_arcade.view().isMenu();
}

void snapshot(const char* path) {
    runMs(20);  // laisse le temps à la vue de dessiner la dernière image
    host::savePPM(path);
}

Game* game() { return g_arcade.controller().game(); }

// ------------------------------------------------------------------------------------------
void testMenu() {
    std::printf("[Menu]\n");
    host::nowMs = 1000;
    // Démarrage comme sur la carte : le M7 prépare la mémoire partagée et l'écran, puis le M4 démarre.
    Arcade_SharedInit();
    CHECK(g_arcade.m7.init(), "init du M7 (écran)");
    g_arcade.m7.step(host::nowMs);
    CHECK(g_arcade.m7.framesRendered() == 1 && g_arcade.m7.lastVersion() == 0, "M7 : écran d'attente du M4");
    host::savePPM("out/0_attente_m4.ppm");
    CHECK(g_arcade.m4.init(), "init du M4 (jeu)");
    runMs(50);
    CHECK(ipc::shared().version >= 1 && g_arcade.m7.lastVersion() == ipc::shared().version, "le menu est passé du M4 au M7");
    CHECK(game() == nullptr && g_arcade.view().isMenu(), "démarrage sur le menu");
    CHECK(g_arcade.view().getTypeGame() == TypeGame::Pong, "Pong sélectionné par défaut");
    press(&In::down);
    CHECK(g_arcade.view().getTypeGame() == TypeGame::SpaceInvaders, "bas -> Space Invaders");
    snapshot("out/1_menu.ppm");
    press(&In::down);
    CHECK(g_arcade.view().getTypeGame() == TypeGame::Pacman, "bas -> Pacman");
    press(&In::down);
    CHECK(g_arcade.view().getTypeGame() == TypeGame::Pong, "bas -> retour à Pong (boucle)");
    press(&In::up);
    CHECK(g_arcade.view().getTypeGame() == TypeGame::Pacman, "haut -> Pacman");
    press(&In::down);
}

// ------------------------------------------------------------------------------------------
void testPong() {
    std::printf("[Pong]\n");
    press(&In::select);
    CHECK(game() != nullptr && game()->getState() == GameState::Ready, "SEL -> Pong lancé (READY)");
    CHECK(g_arcade.view().displayedCount() == 2, "balle + raquette affichées");
    runMs(20);
    CHECK(sceneMatchesView(), "Scene reçue par le M7 = vue du M4 (Pong)");
    runMs(1300);
    CHECK(game()->isPlaying(), "READY -> PLAY");
    CHECK(game()->getState() == GameState::Play, "pas de pause au relâchement du SEL du menu");

    // pause par appui court sur SEL
    press(&In::select);
    CHECK(game()->isPause(), "SEL court -> PAUSE");
    snapshot("out/3_pause.ppm");
    press(&In::select);
    CHECK(game()->isPlaying(), "SEL court -> reprise");

    // la raquette suit la balle -> 5 rebonds
    Pong* p = static_cast<Pong*>(game());
    int guard = 0;
    while (!p->isOver() && guard++ < 60000) {
        const int ball = p->getBall().getX() + p->getBall().sizeX() / 2;
        const int pad = p->getPaddle().getX() + p->getPaddle().sizeX() / 2;
        g_in = {};
        g_in.left = ball < pad - 8;
        g_in.right = ball > pad + 8;
        runMs(1);
        if (p->getScore() == 3 && guard % 500 == 0) host::savePPM("out/2_pong.ppm");
    }
    g_in = {};
    CHECK(p->isWin() && p->getScore() == 5, "Pong : 5 rebonds -> YOU WIN");
    snapshot("out/4_pong_win.ppm");

    // SEL = Entrée -> rejouer
    press(&In::select);
    CHECK(game()->getState() == GameState::Ready && game()->getScore() == 0, "SEL en fin de partie -> rejouer");

    // appui long -> menu
    press(&In::select, cfg::LONG_PRESS_MS + 100);
    CHECK(game() == nullptr && g_arcade.view().isMenu(), "SEL long -> menu");
    CHECK(g_arcade.view().displayedCount() == 0, "plus aucune entité affichée au menu");
}

// ------------------------------------------------------------------------------------------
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
    press(&In::button);  // WAKEUP lance aussi le jeu
    CHECK(game() != nullptr, "WAKEUP -> Space Invaders lancé");
    Spaceinvaders* s = static_cast<Spaceinvaders*>(game());
    CHECK(s->getEnemies().getList().size() == 10, "10 envahisseurs (2 x 5)");
    CHECK(g_arcade.view().displayedCount() == 11, "vaisseau + 10 envahisseurs affichés");
    runMs(20);
    CHECK(sceneMatchesView(), "Scene reçue par le M7 = vue du M4 (Space Invaders)");
    runMs(1300);
    CHECK(s->isPlaying(), "READY -> PLAY");

    int wins = 0, losses = 0, kills = 0;
    bool saved = false;
    for (int round = 0; round < 6; ++round) {
        int guard = 0;
        while (!s->isOver() && guard++ < 300000) {
            // pilote : se place sous l'envahisseur le plus bas et tire ; esquive les missiles ennemis
            const Sprite& ship = s->getSprite();
            const int sc = ship.getX() + ship.sizeX() / 2;
            int target = sc;
            int lowest = -1;
            for (const Entity* e : s->getEnemies().getList()) {
                if (e->getY() > lowest) { lowest = e->getY(); target = e->getX() + e->sizeX() / 2; }
            }
            bool danger = false;
            int dangerX = 0;
            for (const Bullet* b : s->getBullets()) {
                if (b->isAlive() && b->getSpeed() > 0 && b->getY() > 230 && b->getX() > ship.getX() - 15 &&
                    b->getX() < ship.getX() + ship.sizeX() + 15) {
                    danger = true;
                    dangerX = b->getX();
                }
            }
            g_in = {};
            if (danger) {
                g_in.left = dangerX > sc || ship.getX() + ship.sizeX() >= Spaceinvaders::SIZE - 10;
                g_in.right = !g_in.left;
            } else {
                g_in.left = target < sc - 6;
                g_in.right = target > sc + 6;
                g_in.button = true;
            }
            const int before = s->getScore();
            runMs(5);
            if (s->getScore() > before) ++kills;
            if (s->getBullets().size() > Spaceinvaders::MAX_BULLETS) CHECK(false, "réserve de missiles dépassée");
            if (g_arcade.view().displayedCount() != aliveSI(*s)) {
                CHECK(false, "vue désynchronisée du modèle");
                break;
            }
            if (!saved && s->getScore() >= 30 && s->getBullets().size() >= 2) {
                saved = true;
                host::savePPM("out/5_space_invaders.ppm");
            }
        }
        g_in = {};
        if (s->isWin()) ++wins;
        else if (s->isLost()) ++losses;
        press(&In::select);  // rejouer
        s = static_cast<Spaceinvaders*>(game());
        runMs(1300);
    }
    std::printf("  6 parties en pilote auto : %d gagnées, %d perdues, %d envahisseurs abattus\n", wins, losses, kills);
    CHECK(kills > 0, "des envahisseurs sont abattus (+10 points)");
    CHECK(wins + losses == 6, "chaque partie se termine");
    press(&In::select, cfg::LONG_PRESS_MS + 100);
    CHECK(game() == nullptr, "retour au menu");
}

// ------------------------------------------------------------------------------------------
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

void testPacman() {
    std::printf("[Pacman]\n");
    press(&In::down);  // le menu est resté sur Space Invaders
    CHECK(g_arcade.view().getTypeGame() == TypeGame::Pacman, "Pacman sélectionné");
    snapshot("out/0_menu_pacman.ppm");
    press(&In::select);
    PacmanGame* pm = static_cast<PacmanGame*>(game());
    CHECK(pm != nullptr, "Pacman lancé");
    const int pellets0 = pm->getMaze().pelletsLeft();
    CHECK(pellets0 == 150, "150 gommes");
    CHECK(g_arcade.view().displayedCount() == 5, "Pacman + 4 fantômes affichés");
    runMs(20);
    CHECK(sceneMatchesView() && ipc::shared().scene.hasMaze == 1, "Scene reçue par le M7 = vue du M4 + labyrinthe (Pacman)");
    runMs(1300);
    CHECK(pm->isPlaying(), "READY -> PLAY");

    int wins = 0, losses = 0;
    bool saved = false;
    for (int round = 0; round < 6; ++round) {
        int guard = 0;
        while (!pm->isOver() && guard++ < 400000) {
            int dx = 0, dy = 0;
            pacmanDirection(*pm, dx, dy);
            g_in = {};
            g_in.right = dx > 0;
            g_in.left = dx < 0;
            g_in.down = dy > 0;
            g_in.up = dy < 0;
            runMs(4);
            if (!saved && pm->getScore() >= 400) {
                saved = true;
                host::savePPM("out/6_pacman.ppm");
            }
        }
        g_in = {};
        if (pm->isWin()) ++wins;
        else if (pm->isLost()) ++losses;
        if (round == 0) CHECK(pm->getScore() > 0 && pm->getMaze().pelletsLeft() < pellets0, "des gommes sont mangées (+10)");
        if (pm->isLost() && losses == 1) snapshot("out/7_pacman_game_over.ppm");
        press(&In::button);  // WAKEUP = rejouer aussi
        pm = static_cast<PacmanGame*>(game());
        runMs(1300);
    }
    std::printf("  6 parties en pilote auto : %d gagnées, %d perdues\n", wins, losses);
    CHECK(wins + losses == 6, "chaque partie se termine");
}

}  // namespace

void testDualCore() {
    std::printf("[Double cœur]\n");
    std::printf("  %u scènes publiées par le M4, %u images dessinées par le M7\n",
                static_cast<unsigned>(g_arcade.m4.scenesPublished()), static_cast<unsigned>(g_arcade.m7.framesRendered()));
    CHECK(g_arcade.m7.framesRendered() <= g_arcade.m4.scenesPublished() + 1, "le M7 ne dessine que les nouvelles scènes");
    CHECK(host::heartbeats() > 0, "la LED du M4 clignote");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // affiche chaque ligne tout de suite
    testMenu();
    testPong();
    testSpaceInvaders();
    testPacman();
    testDualCore();
    std::printf("\n%d vérifications, %d échec(s)\n", g_checks, g_failures);
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
