#include "Maze.hpp"
#include <cstring>

namespace {
// '#' mur   '.' gomme   ' ' case vide   'P' départ de Pac-Man   'G' départ d'un fantôme
const char* const LAYOUT[Maze::ROWS] = {
    "###################",
    "#........#........#",
    "#.##.###.#.###.##.#",
    "#.................#",
    "#.##.#.#####.#.##.#",
    "#....#...#...#....#",
    "####.### # ###.####",
    "####.#   G   #.####",
    "####.# ## ## #.####",
    "####.  #GGG#  .####",
    "####.# ##### #.####",
    "####.#       #.####",
    "####.# ##### #.####",
    "#........#........#",
    "#.##.###.#.###.##.#",
    "#..#.....P.....#..#",
    "##.#.#.#####.#.#.##",
    "#....#...#...#....#",
    "#.######.#.######.#",
    "#.................#",
    "###################",
};
}  // namespace

Maze::Maze() : Observable(Kind::Decor) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            char ch = LAYOUT[r][c];
            if (ch == 'P') {
                pacmanX_ = c * TILE;
                pacmanY_ = r * TILE;
                ch = ' ';
            } else if (ch == 'G') {
                if (ghostCount_ < MAX_GHOSTS) {
                    ghostStarts_[ghostCount_][0] = c * TILE;
                    ghostStarts_[ghostCount_][1] = r * TILE;
                    ++ghostCount_;
                }
                ch = ' ';
            } else if (ch == '.') {
                ++pellets_;
            }
            grid_[r][c] = ch;
        }
    }
}

bool Maze::isWall(int col, int row) const {
    return row < 0 || row >= ROWS || col < 0 || col >= COLS || grid_[row][col] == '#';
}

// Mange la gomme de la case (col,row) : renvoie true s'il y en avait une.
bool Maze::eat(int col, int row) {
    if (grid_[row][col] != '.') return false;
    grid_[row][col] = ' ';
    --pellets_;
    notifyObserver();
    return true;
}

void Maze::copyGrid(char out[ROWS][COLS]) const { std::memcpy(out, grid_, sizeof(grid_)); }
