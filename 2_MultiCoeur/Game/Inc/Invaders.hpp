#pragma once
#include "Enemies.hpp"
#include "Entity.hpp"

// Invaders.java : bloc d'envahisseurs (spécialise Enemies) : 2 lignes de 5, le bloc se décale
// à l'horizontale et descend de 20 px à chaque bord. Moins il en reste, plus il va vite.
class Invaders final : public Enemies<Entity, 10> {
public:
    Invaders(Game& game, int maxPositionX);

protected:
    int period() const override;
    void move() override;

private:
    int maxPositionX_;
    int step_ = 2;  // déplacement horizontal par pas (signe = sens)
};
