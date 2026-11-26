#pragma once
#include "Containers.hpp"
#include "Entity.hpp"
#include "Game.hpp"
#include "Maze.hpp"
#include "Observer.hpp"
#include "Scene.hpp"
#include "TypeGame.hpp"

// View.java : la vue - COMMUNE aux 3 jeux.
//
// Elle est coupée en deux :
//   - cette classe est l'OBSERVATEUR du modèle : table des entités à afficher, menu, jeu en
//     cours. Elle ne dessine pas : publish() en fait une photo (Scene), sous le verrou ;
//   - Renderer dessine cette photo à l'écran, hors du verrou (tâche de dessin).
// Pour le contrôleur, rien ne change : il appelle les mêmes méthodes qu'avant.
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

    // --- vers la tâche de dessin ---
    bool needsPublish() const { return dirty_; }  // quelque chose a changé depuis la dernière photo
    void publish(Scene& out);                      // remplit la photo (hors verrou)
    int displayedCount() const { return table_.size(); }

private:
    void reset();
    void updateEntity(const Entity& e);

    FixedList<const Entity, MAX_ENTITIES> table_;
    const Game* current_ = nullptr;
    const Maze* decor_ = nullptr;  // labyrinthe de Pacman (Observable de genre Decor)
    int selected_ = 0;
    bool dirty_ = true;
};
