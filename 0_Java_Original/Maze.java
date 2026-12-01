// Maze.java : modèle du labyrinthe de Pacman (murs, gommes, positions de départ). Observable :
// la vue est notifiée quand une gomme est mangée.
import java.util.ArrayList;
import java.util.List;

public class Maze extends Observable {
    public static final int TILE = 24;
    public static final int STEP = 4;       // pixels par pas de déplacement (doit diviser TILE)

    // '#' mur   '.' gomme   ' ' case vide   'P' départ de Pac-Man   'G' départ d'un fantôme
    private static final String[] LAYOUT = {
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
        "###################"
    };

    public static final int ROWS = LAYOUT.length;
    public static final int COLS = LAYOUT[0].length();
    public static final int WIDTH = COLS * TILE;
    public static final int HEIGHT = ROWS * TILE;

    private final char[][] grid = new char[ROWS][COLS];
    private final List<int[]> ghostStarts = new ArrayList<>();
    private int pacmanX, pacmanY, pellets;

    public Maze() {
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) {
                char ch = LAYOUT[r].charAt(c);
                if (ch == 'P') { pacmanX = c * TILE; pacmanY = r * TILE; ch = ' '; }
                else if (ch == 'G') { ghostStarts.add(new int[] { c * TILE, r * TILE }); ch = ' '; }
                else if (ch == '.') pellets++;
                grid[r][c] = ch;
            }
    }

    public boolean isWall(int col, int row) {
        return row < 0 || row >= ROWS || col < 0 || col >= COLS || grid[row][col] == '#';
    }

    public boolean hasPellet(int col, int row) { return grid[row][col] == '.'; }

    /** Une entité sur la case (col,row) peut-elle avancer d'une case dans la direction (dx,dy) ? */
    public boolean canEnter(int col, int row, int dx, int dy) {
        return (dx != 0 || dy != 0) && !isWall(col + dx, row + dy);
    }

    /** Mange la gomme de la case (col,row) : renvoie true s'il y en avait une. */
    public boolean eat(int col, int row) {
        if (grid[row][col] != '.') return false;
        grid[row][col] = ' ';
        pellets--;
        notifyObserver();
        return true;
    }

    public int pelletsLeft() { return pellets; }
    public int getPacmanX() { return pacmanX; }
    public int getPacmanY() { return pacmanY; }
    public List<int[]> getGhostStarts() { return ghostStarts; }
}
