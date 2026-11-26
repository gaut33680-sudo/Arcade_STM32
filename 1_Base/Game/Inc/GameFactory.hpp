#pragma once
#include <cstddef>
#include "Game.hpp"
#include "PacmanGame.hpp"
#include "Pong.hpp"
#include "Spaceinvaders.hpp"
#include "TypeGame.hpp"

namespace detail {
constexpr std::size_t max3(std::size_t a, std::size_t b, std::size_t c) {
    return a > b ? (a > c ? a : c) : (b > c ? b : c);
}
}  // namespace detail

// GameFactory.java : patron Fabrique. Le contrôleur ne connaît que Game et TypeGame.
// Java : "return new Pong()" ; sans tas, la fabrique possède UN emplacement mémoire, assez grand
// pour le plus gros des jeux, et y construit le jeu demandé (placement new) après avoir détruit
// la partie précédente.
class GameFactory {
public:
    GameFactory() = default;
    GameFactory(const GameFactory&) = delete;
    GameFactory& operator=(const GameFactory&) = delete;
    ~GameFactory() { release(); }

    Game& createGame(TypeGame type);
    void release();  // détruit la partie en cours (retour au menu)

private:
    static constexpr std::size_t SIZE = detail::max3(sizeof(Pong), sizeof(Spaceinvaders), sizeof(PacmanGame));
    static constexpr std::size_t ALIGN = detail::max3(alignof(Pong), alignof(Spaceinvaders), alignof(PacmanGame));

    alignas(ALIGN) unsigned char storage_[SIZE];
    Game* current_ = nullptr;
    TypeGame type_ = TypeGame::Pong;
};
