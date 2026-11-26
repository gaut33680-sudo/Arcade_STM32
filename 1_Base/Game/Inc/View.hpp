#pragma once
#include "Canvas.hpp"
#include "Containers.hpp"
#include "Entity.hpp"
#include "Game.hpp"
#include "Observer.hpp"
#include "TypeGame.hpp"

// View.java : la vue - COMMUNE aux 3 jeux. Observer du modèle : table des entités à afficher
// (≈ Hashtable<Entity, JLabel>) ; le fond est dessiné par le jeu lui-même (paintBackground).
// Elle porte aussi le menu (≈ la liste déroulante JComboBox<TypeGame> de la fenêtre Java).
// render() redessine toute l'image dans le tampon caché, affiché d'un coup (double tampon).
class View : public Observer {
public:
    static constexpr int MAX_ENTITIES = 40;

    void update(Observable& objet) override;

    // --- menu ---
    void showMenu();
    bool isMenu() const { return current_ == nullptr; }
    TypeGame getTypeGame() const { return typeGameAt(selected_); }
    void selectNext();
    void selectPrevious();

    // --- jeu ---
    void setGame(const Game& g);

    bool needsRedraw() const { return dirty_; }
    void render(Canvas& canvas);
    int displayedCount() const { return table_.size(); }

private:
    void reset();
    void updateEntity(const Entity& e);
    void renderMenu(Canvas& canvas) const;
    void renderGame(Canvas& canvas) const;

    FixedList<const Entity, MAX_ENTITIES> table_;
    const Game* current_ = nullptr;
    int selected_ = 0;
    bool dirty_ = true;
};
