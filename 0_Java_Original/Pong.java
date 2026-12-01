// Pong.java : jeu de Pong (TP1). Une balle, une raquette (Sprite commun), 5 rebonds pour gagner.
// La boucle de jeu (10 ms) vient de Game : il ne reste ici que les règles.
public class Pong extends Game {
    private static final int SIZE = 400;
    private static final int SPEED = 2;               // pixels par tick (10 ms)
    private static final int REBOUNDS_TO_WIN = 5;

    private final Entity ball;
    private final Sprite paddle;
    private int speedX = SPEED, speedY = SPEED;

    public Pong() {
        super(SIZE, SIZE, 3, 10);
        ball = track(new Entity("ball.png", 0, 0));
        paddle = track(new Sprite("paddle.png", 200, 300, SIZE));
    }

    public Entity getBall() { return ball; }
    public Sprite getPaddle() { return paddle; }

    @Override public void moveLeft()  { paddle.moveLeft(); }
    @Override public void moveRight() { paddle.moveRight(); }

    @Override
    protected void tick() {
        if (ball.getX() + ball.sizeX() >= SIZE) speedX = -SPEED;
        if (ball.getX() <= 0) speedX = SPEED;
        if (ball.getY() <= 0) speedY = SPEED;

        // la balle touche la raquette en descendant : rebond (une seule fois, car elle repart vers le haut)
        if (speedY > 0 && ball.collides(paddle)) {
            speedY = -SPEED;
            addScore(1);
            if (score >= REBOUNDS_TO_WIN) {
                win();
                return;
            }
        }
        ball.move(speedX, speedY);

        // la balle est passée sous la raquette
        if (ball.getY() > paddle.getY()) loseLife();
    }

    @Override
    protected void resetRound() {
        ball.setX(0);
        ball.setY(0);
        speedX = SPEED;
        speedY = SPEED;
        ball.notifyObserver();
    }
}
