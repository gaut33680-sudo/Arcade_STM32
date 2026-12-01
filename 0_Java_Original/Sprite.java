// Sprite.java : lutin horizontal piloté au clavier (TP2) - COMMUN à Pong (raquette)
// et Space Invaders (vaisseau). Se déplace de 10 px à gauche/droite sans sortir de la zone.
public class Sprite extends Entity {
    private static final int STEP = 10;
    private final int maxPositionX;     // largeur de la zone de jeu

    public Sprite(String imgPath, int x, int y, int maxPositionX) {
        super(imgPath, x, y);
        this.maxPositionX = maxPositionX;
    }

    public void moveRight() {
        if (getX() + sizeX() + STEP <= maxPositionX) move(STEP, 0);
    }

    public void moveLeft() {
        if (getX() - STEP >= 0) move(-STEP, 0);
    }
}
