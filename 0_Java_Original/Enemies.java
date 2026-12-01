// Enemies.java : bloc d'ennemis animé par son propre thread (TP2, partie IV)
// COMMUN à Space Invaders (Invaders) et Pacman (Ghosts).
// Le thread n'avance que lorsque le jeu est à l'état PLAY, et sous le verrou du jeu.
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public abstract class Enemies<T extends Entity> implements Runnable {
    protected final Game game;
    protected final List<T> sprites = new CopyOnWriteArrayList<>();
    protected volatile boolean alive = true;
    private final int speed;                      // période de base du thread, en ms

    protected Enemies(Game game, int speed) {
        this.game = game;
        this.speed = speed;
    }

    public int getSpeed() { return speed; }
    public List<T> getList() { return sprites; }
    public boolean isalive() { return alive; }

    /** Arrête le thread. */
    public void kill() {
        alive = false;
    }

    /** Période courante (peut dépendre de l'état du bloc). */
    protected int period() { return speed; }

    /** Déplace le bloc d'ennemis (appelé sous le verrou du jeu). */
    protected abstract void move();

    /** Replace les ennemis à leur position de départ (après une vie perdue). */
    public void reset() { }

    @Override
    public void run() {
        while (alive && game.isAlive()) {
            try {
                Thread.sleep(period());
            } catch (InterruptedException e) {
                return;
            }
            if (!game.isPlaying()) continue;
            synchronized (game.getLock()) {
                if (!alive || !game.isPlaying()) continue;
                move();
                game.enemiesMoved();
            }
        }
    }
}
