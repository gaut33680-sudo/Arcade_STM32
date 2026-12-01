// Spaceinvaders.java : jeu Space Invaders (TP2/TP3). Threads : boucle du jeu (Game),
// bloc d'envahisseurs (Invaders), et un thread par missile (Bullet).
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public class Spaceinvaders extends Game {
    private static final int SIZE = 400;
    private static final int SHIP_Y = 340;
    private static final double SHOOT_PROBABILITY = 0.003;   // par envahisseur et par tick (15 ms)
    private static final int MAX_ENEMY_BULLETS = 4;
    private static final int FIRE_DELAY_MS = 300;

    private final Sprite sprite;
    private final Invaders enemies;
    private final List<Bullet> bullets = new CopyOnWriteArrayList<>();
    private long lastShot;

    public Spaceinvaders() {
        super(SIZE, SIZE, 3, 15);
        sprite = track(new Sprite("sprite1.png", 200, SHIP_Y, SIZE));
        enemies = new Invaders(this, SIZE);
        for (Entity e : enemies.getList()) track(e);
    }

    public Invaders getEnemies() { return enemies; }
    public List<Bullet> getBullets() { return bullets; }
    public Sprite getSprite() { return sprite; }

    @Override public void moveLeft()  { sprite.moveLeft(); }
    @Override public void moveRight() { sprite.moveRight(); }

    /** L'action de Space Invaders est de tirer (avec un délai minimal entre deux tirs). */
    @Override
    public void action() {
        synchronized (lock) {
            long now = System.currentTimeMillis();
            if (state != GameState.PLAY || now - lastShot < FIRE_DELAY_MS) return;
            lastShot = now;
            launchBullet(sprite.getX() + sprite.sizeX() / 2 - 1, sprite.getY() - 20, -5);
        }
    }

    private void launchBullet(int x, int y, int speed) {
        Bullet bullet = new Bullet(this, speed, "shoot1.png", x, y, SIZE);
        bullets.add(bullet);
        track(bullet);
        Thread t = new Thread(bullet, "bullet");
        t.setDaemon(true);
        t.start();
    }

    private int enemyBullets() {
        int n = 0;
        for (Bullet b : bullets) if (b.getSpeed() > 0) n++;
        return n;
    }

    // --- threads ---
    @Override
    public void start() {
        super.start();
        Thread t = new Thread(enemies, "invaders");
        t.setDaemon(true);
        t.start();
    }

    @Override
    public void stop() {
        super.stop();
        enemies.kill();                                  // les missiles s'arrêtent seuls (jeu non vivant)
    }

    // --- règles ---
    @Override
    protected void tick() {
        for (Entity e : enemies.getList())               // un envahisseur tire au hasard
            if (enemyBullets() < MAX_ENEMY_BULLETS && Math.random() < SHOOT_PROBABILITY)
                launchBullet(e.getX() + e.sizeX() / 2, e.getY() + e.sizeY(), 2);
        collisions();
        if (state == GameState.PLAY && enemies.getList().isEmpty()) win();
    }

    /** Appelé après chaque déplacement du bloc : un envahisseur a-t-il atteint le vaisseau ? */
    @Override
    protected void enemiesMoved() {
        for (Entity e : enemies.getList())
            if (e.getY() + e.sizeY() >= sprite.getY()) {
                lives = 0;
                setState(GameState.LOST);
                return;
            }
    }

    private void collisions() {
        for (Bullet bullet : bullets) {
            if (!bullet.isalive()) {                     // sorti de l'écran : on l'oublie
                bullets.remove(bullet);
                untrack(bullet);
                continue;
            }
            if (bullet.getSpeed() > 0) {                 // missile ennemi <-> vaisseau
                if (bullet.collides(sprite)) {
                    discard(bullet);
                    loseLife();
                    return;
                }
            } else {                                     // missile du joueur <-> envahisseur
                for (Entity enemy : enemies.getList()) {
                    if (bullet.collides(enemy)) {
                        enemies.getList().remove(enemy);
                        discard(enemy);
                        discard(bullet);
                        addScore(10);
                        break;
                    }
                }
            }
        }
    }

    private void discard(Entity e) {
        e.kill();
        untrack(e);
        if (e instanceof Bullet) bullets.remove(e);
    }

    @Override
    protected void resetRound() {
        for (Bullet b : new ArrayList<>(bullets)) discard(b);
        sprite.setX(200);
        sprite.notifyObserver();
    }
}
