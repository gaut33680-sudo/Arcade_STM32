#pragma once
#include <cstdint>
#include "GameState.hpp"
#include "Maze.hpp"

// Scene : la « photo » de ce qu'il faut afficher.
//
// Version FreeRTOS : la tâche de dessin prend le verrou, demande à la vue de remplir une Scene
// (View::publish, une simple copie de quelques centaines d'octets), rend le verrou, puis dessine
// cette photo (Renderer::render). Le dessin, qui est long, se fait donc SANS le verrou : les
// tâches du jeu ne restent jamais bloquées pendant qu'on dessine.

struct SceneSprite {
    int16_t x, y;      // position dans la zone de jeu (pixels)
    uint8_t image;     // numéro de l'image (voir ImageTable.hpp)
    uint8_t reserved;
};

struct Scene {
    static constexpr int MAX_SPRITES = 40;

    uint8_t menu;          // 1 : afficher le menu ; 0 : afficher la partie
    uint8_t selected;      // jeu sélectionné (numéro dans TypeGame)
    uint8_t state;         // GameState de la partie
    uint8_t reserved0;
    int16_t width, height; // taille de la zone de jeu
    int32_t score, lives;
    uint32_t background;   // couleur de fond (0xAARRGGBB)
    uint8_t spriteCount;   // nombre de cases utilisées dans sprites[]
    uint8_t hasMaze;       // 1 : maze[][] contient le labyrinthe de Pacman
    uint8_t reserved1[2];
    SceneSprite sprites[MAX_SPRITES];
    char maze[Maze::ROWS][Maze::COLS];  // '#' mur, '.' gomme, ' ' vide
};
