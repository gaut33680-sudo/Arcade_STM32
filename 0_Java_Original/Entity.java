// Entity.java : entité dessinable (TP1) - COMMUNE aux 3 jeux.
// Observable : la vue est notifiée à chaque déplacement ou destruction.
import javax.swing.ImageIcon;

public class Entity extends Observable {
    // volatile : écrits par les threads du jeu, lus par le thread Swing (affichage)
    protected volatile int x, y;
    protected volatile ImageIcon image;
    protected volatile boolean alive = true;

    public Entity(String imgPath, int x, int y) {
        this(Images.load(imgPath), x, y);
    }

    public Entity(ImageIcon icon, int x, int y) {
        this.x = x;
        this.y = y;
        this.image = icon;
    }

    public ImageIcon getimage() { return image; }
    public int getX() { return x; }
    public int getY() { return y; }
    public void setX(int x) { this.x = x; }
    public void setY(int y) { this.y = y; }
    public int sizeX() { return image.getIconWidth(); }
    public int sizeY() { return image.getIconHeight(); }
    public boolean isalive() { return alive; }

    public void kill() {
        alive = false;
        notifyObserver();           // indispensable pour que la vue efface l'image
    }

    public void move(int shiftX, int shiftY) {
        x += shiftX;
        y += shiftY;
        notifyObserver();
    }

    public boolean collides(final Entity e) {
        return collides(e, 0);
    }

    /**
     * Collision de boîtes englobantes ; margin rétrécit chaque boîte pour ne compter
     * que les vrais contacts (et non un simple frôlement).
     */
    public boolean collides(final Entity e, int margin) {
        int xm1 = getX() + margin;
        int ym1 = getY() + margin;
        int xp1 = getX() + sizeX() - margin;
        int yp1 = getY() + sizeY() - margin;
        int xm2 = e.getX() + margin;
        int ym2 = e.getY() + margin;
        int xp2 = e.getX() + e.sizeX() - margin;
        int yp2 = e.getY() + e.sizeY() - margin;
        return xm2 < xp1 && xm1 < xp2 && ym2 < yp1 && ym1 < yp2;
    }
}
