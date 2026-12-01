// Invaders.java : bloc d'envahisseurs (TP2, partie IV). Spécialise Enemies : 2 lignes de 5,
// le bloc se décale à l'horizontale et descend de 20 px à chaque bord atteint.
// Plus il reste d'envahisseurs, plus il va vite (la période du thread diminue).
public class Invaders extends Enemies<Entity> {
    private final int maxPositionX;
    private int step = 2;                              // déplacement horizontal par pas (signe = sens)

    public Invaders(Game game, int maxPositionX) {
        super(game, 100);
        this.maxPositionX = maxPositionX;
        for (int line = 0; line < 2; line++)
            for (int col = 0; col < 5; col++)
                sprites.add(new Entity("sprite2.png", 50 + col * 40, 30 + line * 40));
    }

    @Override
    protected int period() {
        return Math.max(25, 20 + 8 * sprites.size());
    }

    @Override
    protected void move() {
        boolean hitBorder = false;
        for (Entity e : sprites)
            if (e.getX() + step < 0 || e.getX() + e.sizeX() + step > maxPositionX) {
                hitBorder = true;
                break;
            }
        if (hitBorder) {
            step = -step;
            for (Entity e : sprites) e.move(0, 20);
        } else {
            for (Entity e : sprites) e.move(step, 0);
        }
    }
}
