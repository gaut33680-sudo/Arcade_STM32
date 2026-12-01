// Bullet.java : missile de Space Invaders (TP2). Entity + Runnable : un thread par missile.
// Le missile n'avance que si le jeu est à l'état PLAY ; il meurt en sortant de la zone de jeu.
public class Bullet extends Entity implements Runnable {
    private final Game game;
    private final int maxPositionY;
    private final int speed;

    public Bullet(Game game, int speed, String imgPath, int x, int y, int maxPositionY) {
        super(imgPath, x, y);
        this.game = game;
        this.speed = speed;
        this.maxPositionY = maxPositionY;
    }

    public int getSpeed() { return speed; }

    @Override
    public void move(int shiftX, int shiftY) {
        super.move(shiftX, shiftY);
        if (getY() < 0 || getY() > maxPositionY) kill();
    }

    @Override
    public void run() {
        while (isalive() && game.isAlive()) {
            try {
                Thread.sleep(10);
            } catch (InterruptedException e) {
                return;
            }
            if (!game.isPlaying()) continue;
            synchronized (game.getLock()) {
                if (isalive() && game.isPlaying()) move(0, speed);
            }
        }
    }
}
