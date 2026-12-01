// GridEntity.java : entité du labyrinthe de Pacman (Pacman et fantômes), qui se déplace sur une grille
// par petits pas de Maze.STEP pixels et ne peut changer de direction que lorsqu'elle est exactement sur une case.
import javax.swing.ImageIcon;

public abstract class GridEntity extends Entity {
    protected final int startX, startY;
    protected int dx, dy;                       // direction courante (modifiée sous le verrou du jeu)

    protected GridEntity(ImageIcon icon, int x, int y) {
        super(icon, x, y);
        startX = x;
        startY = y;
    }

    /** L'entité est-elle exactement sur une case de la grille ? */
    protected boolean aligned() {
        return x % Maze.TILE == 0 && y % Maze.TILE == 0;
    }

    protected int col() { return x / Maze.TILE; }
    protected int row() { return y / Maze.TILE; }

    /** Avance d'un pas de Maze.STEP pixels. */
    public abstract void step(Maze maze);

    public void reset() {
        x = startX;
        y = startY;
        dx = dy = 0;
        notifyObserver();
    }
}
