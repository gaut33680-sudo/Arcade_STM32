// Ghosts.java : bloc de fantômes (spécialise Enemies) : un thread les déplace tous (au hasard), 4 px / 40 ms.
public class Ghosts extends Enemies<Ghost> {
    private final Maze maze;

    public Ghosts(Game game, Maze maze) {
        super(game, 40);
        this.maze = maze;
        for (int[] start : maze.getGhostStarts()) sprites.add(new Ghost(start[0], start[1]));
    }

    @Override
    protected void move() {
        for (Ghost g : sprites) g.step(maze);
    }

    @Override
    public void reset() {
        for (Ghost g : sprites) g.reset();
    }
}
