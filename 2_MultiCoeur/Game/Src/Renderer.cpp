#include "Renderer.hpp"
#include "Config.hpp"
#include "Font.hpp"
#include "ImageTable.hpp"
#include "TypeGame.hpp"

namespace {
constexpr uint32_t BACKGROUND = 0xFF1E1E28;  // Color(30, 30, 40)
constexpr uint32_t WHITE = 0xFFFFFFFF;
constexpr uint32_t BLACK = 0xFF000000;
constexpr uint32_t YELLOW = 0xFFFFDD00;      // Color(255, 221, 0)
constexpr uint32_t GREY = 0xFF8C8CA0;
constexpr uint32_t LIFE = 0xFFD02020;        // Color(208, 32, 32)
constexpr uint32_t PINK = 0xFFFF69B4;        // Color(255, 105, 180) : rose vif (format 0xAARRGGBB)
constexpr uint32_t WALL = 0xFF2846FF;        // Color(40, 70, 255)
constexpr uint32_t PELLET = 0xFFFFCDAF;      // Color(255, 205, 175)

void intToText(int value, char* out) {
    char tmp[12];
    int n = 0;
    do { tmp[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
    while (n > 0) *out++ = tmp[--n];
    *out = '\0';
}
}  // namespace

void Renderer::render(const Scene& s, Canvas& canvas) const {
    canvas.clear(BACKGROUND);
    if (s.menu != 0) renderMenu(s, canvas);
    else renderGame(s, canvas);
}

void Renderer::renderWaiting(Canvas& canvas) const {
    canvas.clear(BACKGROUND);
    canvas.drawTextCentered(assets::FONT, cfg::SCREEN_W / 2, 220, "Démarrage du Cortex-M4...", 1, GREY);
}

void Renderer::renderMenu(const Scene& s, Canvas& canvas) const {
    const Font& f = assets::FONT;
    const int cx = cfg::SCREEN_W / 2;
    canvas.drawTextCentered(f, cx, 40, "POO", 3, PINK);
    for (int i = 0; i < TYPE_GAME_COUNT; ++i) {
        const bool sel = (i == s.selected);
        const int y = 140 + i * 60;
        const char* label = typeGameLabel(typeGameAt(i));
        if (sel) {
            const int w = Canvas::textWidth(f, label, 2) + 100;
            canvas.fillRect(cx - w / 2, y - 8, w, 2 * f.height + 16, 0xFF3C3C55);
            canvas.drawText(f, cx - w / 2 + 10, y, ">", 2, YELLOW);
        }
        canvas.drawTextCentered(f, cx, y, label, 2, sel ? YELLOW : WHITE);
    }
    const TypeGame t = typeGameAt(s.selected);
    canvas.drawTextCentered(f, cx, 340, typeGameHelp(t, 0), 1, WHITE);
    canvas.drawTextCentered(f, cx, 364, typeGameHelp(t, 1), 1, WHITE);
    canvas.drawTextCentered(f, cx, 430, "BUÉ, Le GOAT, Le W", 1, WHITE);
}

void Renderer::paintMaze(const Scene& s, Canvas& canvas, int x0, int y0) {
    const int t = Maze::TILE;
    for (int r = 0; r < Maze::ROWS; ++r) {
        for (int c = 0; c < Maze::COLS; ++c) {
            if (s.maze[r][c] == '#') {
                canvas.fillRect(x0 + c * t + 1, y0 + r * t + 1, t - 2, t - 2, WALL);
            } else if (s.maze[r][c] == '.') {
                canvas.fillCircle(x0 + c * t + t / 2, y0 + r * t + t / 2, 2, PELLET);
            }
        }
    }
}

void Renderer::renderGame(const Scene& s, Canvas& canvas) const {
    const Font& f = assets::FONT;
    const int w = s.width, h = s.height;
    const int x0 = (cfg::SCREEN_W - w) / 2, y0 = (cfg::SCREEN_H - h) / 2;
    const GameState state = static_cast<GameState>(s.state);

    // Zone de jeu : fond, décor (labyrinthe de Pacman), puis entités (découpées à la zone)
    canvas.fillRect(x0, y0, w, h, s.background);
    if (s.hasMaze != 0) paintMaze(s, canvas, x0, y0);
    canvas.setClip(x0, y0, w, h);
    for (int i = 0; i < s.spriteCount && i < Scene::MAX_SPRITES; ++i) {
        const SceneSprite& sp = s.sprites[i];
        if (sp.image < assets::IMAGE_COUNT) canvas.drawImage(assets::imageAt(sp.image), x0 + sp.x, y0 + sp.y);
    }
    canvas.resetClip();

    // Score (gauche), vies (droite), aide (bas à gauche)
    const int leftCx = x0 / 2, rightCx = x0 + w + (cfg::SCREEN_W - x0 - w) / 2;
    char text[12];
    intToText(s.score, text);
    canvas.drawTextCentered(f, leftCx, 40, typeGameLabel(typeGameAt(s.selected)), 1, YELLOW);
    canvas.drawTextCentered(f, leftCx, 110, "Score", 1, WHITE);
    canvas.drawTextCentered(f, leftCx, 138, text, 2, YELLOW);
    canvas.drawTextCentered(f, rightCx, 110, "Lives", 1, WHITE);
    for (int i = 0; i < s.lives; ++i) canvas.fillCircle(rightCx - 30 + i * 30, 150, 9, LIFE);
    canvas.drawText(f, 10, 380, "SEL: pause", 1, GREY);
    canvas.drawText(f, 10, 404, "hold SEL: menu", 1, GREY);
    canvas.drawText(f, 10, 428, "WAKEUP: action", 1, GREY);

    // Message d'état (statusLabel)
    const char* title = nullptr;
    switch (state) {
        case GameState::Ready: title = "READY !"; break;
        case GameState::Pause: title = "PAUSE"; break;
        case GameState::Lost:  title = "GAME OVER"; break;
        case GameState::Win:   title = "YOU WIN !"; break;
        case GameState::Play:  break;
    }
    if (title != nullptr) {
        const int bw = (w - 40 < 320) ? w - 40 : 320, bh = 90;
        const int bx = x0 + (w - bw) / 2, by = y0 + (h - bh) / 2;
        canvas.fillRect(bx, by, bw, bh, BLACK);
        const int cx = bx + bw / 2;
        if (state == GameState::Lost || state == GameState::Win) {
            canvas.drawTextCentered(f, cx, by + 12, title, 2, YELLOW);
            canvas.drawTextCentered(f, cx, by + 58, "SEL to replay", 1, YELLOW);
        } else {
            canvas.drawTextCentered(f, cx, by + (bh - 2 * f.height) / 2, title, 2, YELLOW);
        }
    }
}
