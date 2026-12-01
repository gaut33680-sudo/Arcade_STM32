// Game.java : classe de base de TOUS les jeux d'arcade (TP3).
// Elle regroupe ce qui est commun : zone de jeu, état (READY/PLAY/PAUSE/LOST/WIN), score, vies,
// pause, verrou, boucle de jeu (thread), abonnement de la vue à toutes les entités.
// Chaque jeu concret ne définit que ses règles : tick(), commandes clavier, décor.
import java.awt.Color;
import java.awt.Graphics2D;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public abstract class Game extends Observable implements Runnable {
    private static final int READY_MS = 1200;          // durée de l'écran "READY !"

    protected final Object lock = new Object();        // protège le modèle (partagé entre threads)
    protected volatile boolean alive = true;
    protected volatile GameState state = GameState.READY;
    protected volatile int score;
    protected volatile int lives;

    private final int width, height, period;
    private int readyTicks;
    private final List<Observable> subjects = new CopyOnWriteArrayList<>();   // entités observées par la vue
    private volatile Observer viewer;

    /** @param period période de la boucle de jeu, en ms */
    protected Game(int width, int height, int lives, int period) {
        this.width = width;
        this.height = height;
        this.lives = lives;
        this.period = period;
        this.readyTicks = READY_MS / period;
    }

    // --- accesseurs ---
    public int getWidth() { return width; }
    public int getHeight() { return height; }
    public boolean isAlive() { return alive; }
    public boolean isPlaying() { return state == GameState.PLAY; }
    public boolean isPause() { return state == GameState.PAUSE; }
    public boolean isWin() { return state == GameState.WIN; }
    public boolean isLost() { return state == GameState.LOST; }
    public boolean isOver() { return isWin() || isLost(); }
    public GameState getState() { return state; }
    public int getScore() { return score; }
    public int getLives() { return lives; }
    public Object getLock() { return lock; }

    // --- décor (le fond et les éléments non-entités sont dessinés par la vue) ---
    public Color getBackgroundColor() { return Color.WHITE; }
    public void paintBackground(Graphics2D g) { }

    // --- à définir par chaque jeu ---
    /** Un pas de jeu (appelé par la boucle, sous verrou, à l'état PLAY). */
    protected abstract void tick();

    /** Remet la manche à zéro après une vie perdue. */
    protected void resetRound() { }

    /** Appelé (sous verrou) après chaque déplacement du bloc d'ennemis. */
    protected void enemiesMoved() { }

    // --- commandes du joueur (par défaut sans effet) ---
    public void moveLeft() { }
    public void moveRight() { }
    public void moveUp() { }
    public void moveDown() { }
    public void action() { }

    // --- états ---
    protected void setState(GameState s) {
        state = s;
        notifyObserver();
    }

    protected void addScore(int points) {
        score += points;
        notifyObserver();
    }

    /** Une vie en moins : fin de partie, ou nouvelle manche après "READY !". Appelé sous verrou. */
    protected void loseLife() {
        lives--;
        if (lives <= 0) {
            lives = 0;
            setState(GameState.LOST);
        } else {
            resetRound();
            readyTicks = READY_MS / period;
            setState(GameState.READY);
        }
    }

    protected void win() {
        setState(GameState.WIN);
    }

    /** Bascule Play <-> Pause (sans effet dans les autres états). */
    public void togglePlayPause() {
        synchronized (lock) {
            if (state == GameState.PLAY) setState(GameState.PAUSE);
            else if (state == GameState.PAUSE) setState(GameState.PLAY);
        }
    }

    // --- threads ---
    /** Lance la boucle de jeu (les jeux ajoutent leurs propres threads en redéfinissant start()). */
    public void start() {
        Thread loop = new Thread(this, "game-loop");
        loop.setDaemon(true);
        loop.start();
    }

    /** Arrête tous les threads du jeu. */
    public void stop() {
        alive = false;
    }

    @Override
    public void run() {
        while (alive) {
            try {
                Thread.sleep(period);
            } catch (InterruptedException e) {
                return;
            }
            synchronized (lock) {
                if (!alive) return;
                if (state == GameState.READY) {
                    if (--readyTicks <= 0) setState(GameState.PLAY);
                } else if (state == GameState.PLAY) {
                    tick();
                }
            }
        }
    }

    // --- Observer : la vue observe le jeu et chacune de ses entités ---
    /** Enregistre une entité (ou tout Observable) auprès de la vue. */
    protected <T extends Observable> T track(T subject) {
        subjects.add(subject);
        Observer v = viewer;
        if (v != null) subject.add(v);
        subject.notifyObserver();
        return subject;
    }

    /** Oublie une entité détruite. */
    protected void untrack(Observable subject) {
        subjects.remove(subject);
        Observer v = viewer;
        if (v != null) subject.remove(v);
    }

    public void attach(Observer o) {
        viewer = o;
        add(o);
        for (Observable s : subjects) s.add(o);
    }

    public void detach(Observer o) {
        viewer = null;
        remove(o);
        for (Observable s : subjects) s.remove(o);
    }

    /** Notifie la vue de l'état courant (affichage initial). */
    public void refresh() {
        for (Observable s : subjects) s.notifyObserver();
        notifyObserver();
    }
}
