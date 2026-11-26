#pragma once

// TypeGame.java : liste des jeux proposés par le menu (utilisée par la fabrique GameFactory).
enum class TypeGame : unsigned char { Pong, SpaceInvaders, Pacman };

constexpr int TYPE_GAME_COUNT = 3;

inline TypeGame typeGameAt(int i) { return static_cast<TypeGame>(i); }

// Nom affiché dans le menu (Java : toString())
inline const char* typeGameLabel(TypeGame t) {
    switch (t) {
        case TypeGame::Pong: return "Pong";
        case TypeGame::SpaceInvaders: return "Space Invaders";
        case TypeGame::Pacman: return "Pacman";
    }
    return "";
}

// Aide affichée dans le menu (Java : getHelp()), deux lignes
inline const char* typeGameHelp(TypeGame t, int line) {
    switch (t) {
        case TypeGame::Pong:
            return line == 0 ? "Keep the ball in play: 5 rebounds to win." : "Joystick: move the paddle";
        case TypeGame::SpaceInvaders:
            return line == 0 ? "Destroy all the invaders." : "Joystick: move   WAKEUP: fire";
        case TypeGame::Pacman:
            return line == 0 ? "Eat every pellet, avoid the ghosts." : "Joystick: move";
    }
    return "";
}
