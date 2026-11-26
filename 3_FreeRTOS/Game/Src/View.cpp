#include "View.hpp"
#include "ImageTable.hpp"

// --- Observer --------------------------------------------------------------------------
void View::update(Observable& obs) {
    if (obs.kind() == Observable::Kind::Entity) updateEntity(static_cast<const Entity&>(obs));
    else if (obs.kind() == Observable::Kind::Decor) decor_ = &static_cast<const Maze&>(obs);  // seul Maze est un Decor
    dirty_ = true;  // Game (score, vies, état) ou décor (gomme mangée) : nouvelle photo à prendre
}

void View::updateEntity(const Entity& e) {
    if (!e.isAlive()) table_.remove(&e);
    else if (!table_.contains(&e)) table_.add(&e);
}

void View::reset() {
    table_.clear();
    decor_ = nullptr;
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

// --- photo pour la tâche de dessin -----------------------------------------------------------
// Ex-View::render() : au lieu de dessiner, on recopie ce qu'il faut dessiner.
void View::publish(Scene& s) {
    s = Scene{};
    s.menu = (current_ == nullptr) ? 1 : 0;
    s.selected = static_cast<uint8_t>(selected_);
    if (current_ != nullptr) {
        const Game& g = *current_;
        s.state = static_cast<uint8_t>(g.getState());
        s.width = static_cast<int16_t>(g.getWidth());
        s.height = static_cast<int16_t>(g.getHeight());
        s.score = g.getScore();
        s.lives = g.getLives();
        s.background = g.getBackgroundColor();
        for (const Entity* e : table_) {
            const int image = assets::indexOf(e->getImage());
            if (image < 0 || s.spriteCount >= Scene::MAX_SPRITES) continue;
            SceneSprite& sp = s.sprites[s.spriteCount++];
            sp.x = static_cast<int16_t>(e->getX());
            sp.y = static_cast<int16_t>(e->getY());
            sp.image = static_cast<uint8_t>(image);
        }
        if (decor_ != nullptr) {
            s.hasMaze = 1;
            decor_->copyGrid(s.maze);
        }
    }
    dirty_ = false;
}
