#pragma once
#include <cstdint>
#include "GameState.hpp"
#include "Maze.hpp"

// Scene : la « photo » de ce qu'il faut afficher. [CM4 + CM7]
//
// Le Cortex-M4 fait tourner le jeu et remplit une Scene (View::publish) ; le Cortex-M7 la lit
// et la dessine (Renderer::render). C'est le seul lien entre les deux cœurs : le M7 ne voit
// jamais les objets du jeu, seulement cette structure de données simple (pas de pointeurs,
// pas de méthodes virtuelles), identique pour les deux programmes car compilée depuis ce
// même fichier.

struct SceneSprite {
    int16_t x, y;      // position dans la zone de jeu (pixels)
    uint8_t image;     // numéro de l'image (voir ImageTable.hpp) : un pointeur n'aurait pas de
    uint8_t reserved;  //   sens pour l'autre cœur, qui a sa propre copie des images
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

// Ce qui se trouve vraiment en mémoire partagée (SRAM4, 0x38000000, voir les scripts .ld).
struct SharedScene {
    uint32_t version;  // +1 à chaque nouvelle scène publiée par le M4 ; 0 = rien encore
    Scene scene;
};

// Les deux cœurs doivent voir exactement la même disposition en mémoire.
static_assert(sizeof(SceneSprite) == 6, "disposition de SceneSprite");
static_assert(sizeof(Scene) == 664, "disposition de Scene");
static_assert(sizeof(SharedScene) == 668, "disposition de SharedScene");
