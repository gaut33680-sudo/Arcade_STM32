#include "GameFactory.hpp"
#include <new>

Game& GameFactory::createGame(TypeGame type) {
    release();
    switch (type) {
        case TypeGame::Pong:          current_ = new (storage_) Pong(); break;
        case TypeGame::SpaceInvaders: current_ = new (storage_) Spaceinvaders(); break;
        case TypeGame::Pacman:        current_ = new (storage_) PacmanGame(); break;
    }
    type_ = type;
    return *current_;
}

void GameFactory::release() {
    if (current_ == nullptr) return;
    switch (type_) {  // destruction par le type exact (Game n'a pas de destructeur virtuel)
        case TypeGame::Pong:          static_cast<Pong*>(current_)->~Pong(); break;
        case TypeGame::SpaceInvaders: static_cast<Spaceinvaders*>(current_)->~Spaceinvaders(); break;
        case TypeGame::Pacman:        static_cast<PacmanGame*>(current_)->~PacmanGame(); break;
    }
    current_ = nullptr;
}
