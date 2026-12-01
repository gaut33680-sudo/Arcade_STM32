// Pacman.java : le joueur du jeu Pacman. Les méthodes moveXxx() mémorisent la direction souhaitée ;
// step() avance d'un petit pas. Pacman ne tourne que sur une case ; le demi-tour est possible partout.
public class Pacman extends GridEntity {
    private volatile int[] want = { 0, 0 };     // direction demandée (écrite par le thread Swing)

    public Pacman(int x, int y) {
        super(Images.tile("pacman.png", true), x, y);
    }

    public void moveRight() { want = new int[] { 1, 0 }; }
    public void moveLeft()  { want = new int[] { -1, 0 }; }
    public void moveUp()    { want = new int[] { 0, -1 }; }
    public void moveDown()  { want = new int[] { 0, 1 }; }

    @Override
    public void step(Maze maze) {
        int[] w = want;
        if (aligned()) {
            if (maze.canEnter(col(), row(), w[0], w[1])) {      // tourne si la direction demandée est libre
                dx = w[0];
                dy = w[1];
            }
            if (!maze.canEnter(col(), row(), dx, dy)) {          // mur devant : on s'arrête
                dx = 0;
                dy = 0;
                return;
            }
        } else if ((dx != 0 || dy != 0) && w[0] == -dx && w[1] == -dy) {
            dx = w[0];                                           // demi-tour entre deux cases
            dy = w[1];
        }
        move(dx * Maze.STEP, dy * Maze.STEP);
    }

    @Override
    public void reset() {
        want = new int[] { 0, 0 };
        super.reset();
    }
}
