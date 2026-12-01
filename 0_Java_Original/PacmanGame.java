// PacmanGame.java : le jeu Pacman. Threads : boucle du jeu (Game, 30 ms) qui avance Pacman, et bloc
// de fantômes (Ghosts, 40 ms). Tout accès au modèle se fait sous le verrou de Game.
import java.awt.Color;
import java.awt.Graphics2D;

public class PacmanGame extends Game {
    private static final int PELLET_POINTS = 10;

    private final Maze maze;
    private final Pacman pacman;
    private final Ghosts enemies;

    public PacmanGame() {
        super(Maze.WIDTH, Maze.HEIGHT, 3, 30);
        maze = track(new Maze());
        pacman = track(new Pacman(maze.getPacmanX(), maze.getPacmanY()));
        enemies = new Ghosts(this, maze);
        for (Ghost g : enemies.getList()) track(g);
    }

    @Override public void moveLeft()  { pacman.moveLeft(); }
    @Override public void moveRight() { pacman.moveRight(); }
    @Override public void moveUp()    { pacman.moveUp(); }
    @Override public void moveDown()  { pacman.moveDown(); }

    // --- décor : labyrinthe et gommes ---
    @Override
    public Color getBackgroundColor() { return Color.BLACK; }

    @Override
    public void paintBackground(Graphics2D g) {
        int t = Maze.TILE;
        for (int r = 0; r < Maze.ROWS; r++)
            for (int c = 0; c < Maze.COLS; c++) {
                if (maze.isWall(c, r)) {
                    g.setColor(new Color(40, 70, 255));
                    g.fillRect(c * t + 1, r * t + 1, t - 2, t - 2);
                } else if (maze.hasPellet(c, r)) {
                    g.setColor(new Color(255, 205, 175));
                    g.fillOval(c * t + t / 2 - 2, r * t + t / 2 - 2, 4, 4);
                }
            }
    }

    // --- threads ---
    @Override
    public void start() {
        super.start();
        Thread t = new Thread(enemies, "ghosts");
        t.setDaemon(true);
        t.start();
    }

    @Override
    public void stop() {
        super.stop();
        enemies.kill();
    }

    // --- règles ---
    @Override
    protected void tick() {
        pacman.step(maze);
        int half = Maze.TILE / 2;                      // gomme sous le centre de Pacman
        if (maze.eat((pacman.getX() + half) / Maze.TILE, (pacman.getY() + half) / Maze.TILE)) addScore(PELLET_POINTS);
        if (hitByGhost()) return;
        if (maze.pelletsLeft() == 0) win();
    }

    @Override
    protected void enemiesMoved() {
        hitByGhost();
    }

    /** Pacman touche un fantôme : une vie en moins (appelé sous verrou). */
    private boolean hitByGhost() {
        if (!isPlaying()) return false;
        for (Ghost g : enemies.getList())
            if (pacman.collides(g, 6)) {
                loseLife();
                return true;
            }
        return false;
    }

    @Override
    protected void resetRound() {
        pacman.reset();
        enemies.reset();
    }
}
