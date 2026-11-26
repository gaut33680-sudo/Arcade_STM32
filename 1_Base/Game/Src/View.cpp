#include "View.hpp"
#include "Config.hpp"
#include "Font.hpp"

namespace {
constexpr uint32_t BACKGROUND = 0xFF1E1E28;  // Color(30, 30, 40)
constexpr uint32_t WHITE = 0xFFFFFFFF;
constexpr uint32_t BLACK = 0xFF000000;
constexpr uint32_t YELLOW = 0xFFFFDD00;      // Color(255, 221, 0)
constexpr uint32_t GREY = 0xFF8C8CA0;
constexpr uint32_t LIFE = 0xFFD02020;        // Color(208, 32, 32)
constexpr uint32_t PINK = 0xFFFF69B4;        // Color(255, 105, 180) : rose vif (format 0xAARRGGBB)

void intToText(int value, char* out) {
    char tmp[12];
    int n = 0;
    do { tmp[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
    while (n > 0) *out++ = tmp[--n];
    *out = '\0';
}
}  // namespace

// --- Observer --------------------------------------------------------------------------
void View::update(Observable& obs) {
    if (obs.kind() == Observable::Kind::Entity) updateEntity(static_cast<const Entity&>(obs));
    dirty_ = true;  // Game (score, vies, état) ou décor (gomme mangée) : on redessine
}

void View::updateEntity(const Entity& e) {
    if (!e.isAlive()) table_.remove(&e);
    else if (!table_.contains(&e)) table_.add(&e);
}

void View::reset() {
    table_.clear();
    dirty_ = true;
}

// --- menu --------------------------------------------------------------------------------
void View::showMenu() {
    reset();
    current_ = nullptr;
}

void View::selectNext() {
    selected_ = (selected_ + 1) % TYPE_GAME_COUNT;
    dirty_ = true;
}

void View::selectPrevious() {
    selected_ = (selected_ + TYPE_GAME_COUNT - 1) % TYPE_GAME_COUNT;
    dirty_ = true;
}

void View::setGame(const Game& g) {
    reset();
    current_ = &g;
}

// --- rendu -------------------------------------------------------------------------------
void View::render(Canvas& canvas) {
    canvas.clear(BACKGROUND);
    if (current_ == nullptr) renderMenu(canvas);
    else renderGame(canvas);
    dirty_ = false;
}

void View::renderMenu(Canvas& canvas) const {
    const Font& f = assets::FONT;
    const int cx = cfg::SCREEN_W / 2;
    canvas.drawTextCentered(f, cx, 40, "POO", 3, PINK);
    for (int i = 0; i < TYPE_GAME_COUNT; ++i) {
        const bool sel = (i == selected_);
        const int y = 140 + i * 60;
        const char* label = typeGameLabel(typeGameAt(i));
        if (sel) {
            const int w = Canvas::textWidth(f, label, 2) + 100;
            canvas.fillRect(cx - w / 2, y - 8, w, 2 * f.height + 16, 0xFF3C3C55);
            canvas.drawText(f, cx - w / 2 + 10, y, ">", 2, YELLOW);
        }
        canvas.drawTextCentered(f, cx, y, label, 2, sel ? YELLOW : WHITE);
    }
    const TypeGame t = getTypeGame();
    canvas.drawTextCentered(f, cx, 340, typeGameHelp(t, 0), 1, WHITE);
    canvas.drawTextCentered(f, cx, 364, typeGameHelp(t, 1), 1, WHITE);
    canvas.drawTextCentered(f, cx, 430, "BUÉ, Le GOAT, Le W", 1, WHITE);
}

void View::renderGame(Canvas& canvas) const {
    const Font& f = assets::FONT;
    const Game& g = *current_;
    const int w = g.getWidth(), h = g.getHeight();
    const int x0 = (cfg::SCREEN_W - w) / 2, y0 = (cfg::SCREEN_H - h) / 2;

    // Zone de jeu : fond, décor dessiné par le jeu, puis entités (découpées à la zone)
    canvas.fillRect(x0, y0, w, h, g.getBackgroundColor());
    g.paintBackground(canvas, x0, y0);
    canvas.setClip(x0, y0, w, h);
    for (const Entity* e : table_) canvas.drawImage(e->getImage(), x0 + e->getX(), y0 + e->getY());
    canvas.resetClip();

    // Score (gauche), vies (droite), aide (bas à gauche)
    const int leftCx = x0 / 2, rightCx = x0 + w + (cfg::SCREEN_W - x0 - w) / 2;
    char text[12];
    intToText(g.getScore(), text);
    canvas.drawTextCentered(f, leftCx, 40, typeGameLabel(getTypeGame()), 1, YELLOW);
    canvas.drawTextCentered(f, leftCx, 110, "Score", 1, WHITE);
    canvas.drawTextCentered(f, leftCx, 138, text, 2, YELLOW);
    canvas.drawTextCentered(f, rightCx, 110, "Lives", 1, WHITE);
    for (int i = 0; i < g.getLives(); ++i) canvas.fillCircle(rightCx - 30 + i * 30, 150, 9, LIFE);
    canvas.drawText(f, 10, 380, "SEL: pause", 1, GREY);
    canvas.drawText(f, 10, 404, "hold SEL: menu", 1, GREY);
    canvas.drawText(f, 10, 428, "WAKEUP: action", 1, GREY);

    // Message d'état (statusLabel)
    const char* title = nullptr;
    switch (g.getState()) {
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
        if (g.isOver()) {
            canvas.drawTextCentered(f, cx, by + 12, title, 2, YELLOW);
            canvas.drawTextCentered(f, cx, by + 58, "SEL to replay", 1, YELLOW);
        } else {
            canvas.drawTextCentered(f, cx, by + (bh - 2 * f.height) / 2, title, 2, YELLOW);
        }
    }
}
