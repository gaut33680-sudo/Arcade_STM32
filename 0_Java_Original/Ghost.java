// Ghost.java : un fantôme. Se déplace au hasard : nouvelle direction choisie uniquement sur une case.
import java.util.ArrayList;
import java.util.List;
import java.util.Random;

public class Ghost extends GridEntity {
    private static final int[][] DIRS = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    private static final Random RND = new Random();

    public Ghost(int x, int y) {
        super(Images.tile("ghost.png", false), x, y);
    }

    @Override
    public void step(Maze maze) {
        if (aligned()) chooseDirection(maze);
        if (dx == 0 && dy == 0) return;
        move(dx * Maze.STEP, dy * Maze.STEP);
    }

    /** Direction libre au hasard, sans demi-tour sauf en cul-de-sac. */
    private void chooseDirection(Maze maze) {
        List<int[]> options = new ArrayList<>();
        for (int[] d : DIRS)
            if (!(d[0] == -dx && d[1] == -dy) && maze.canEnter(col(), row(), d[0], d[1])) options.add(d);
        if (options.isEmpty()) options.add(new int[] { -dx, -dy });
        int[] pick = options.get(RND.nextInt(options.size()));
        if (maze.canEnter(col(), row(), pick[0], pick[1])) {
            dx = pick[0];
            dy = pick[1];
        } else {
            dx = 0;
            dy = 0;
        }
    }
}
