// Images.java : chargement des images (COMMUN aux 3 jeux).
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.net.URL;
import javax.imageio.ImageIO;
import javax.swing.ImageIcon;

public final class Images {
    private Images() { }

    /** Charge une ressource image telle quelle (Pong, Space Invaders). */
    public static ImageIcon load(String path) {
        URL url = Images.class.getResource(path);
        if (url == null) throw new IllegalStateException("Ressource introuvable : " + path);
        return new ImageIcon(url);
    }

    /**
     * Charge une image de personnage de labyrinthe (Pacman) : supprime le halo transparent,
     * recadre et centre le dessin dans une image TILE x TILE.
     * stripGrayRows : retire la barre grise parasite en bas du sprite Pac-Man.
     */
    public static ImageIcon tile(String path, boolean stripGrayRows) {
        URL url = Images.class.getResource(path);
        if (url == null) throw new IllegalStateException("Ressource introuvable : " + path);
        BufferedImage src;
        try {
            src = ImageIO.read(url);
        } catch (IOException e) {
            throw new IllegalStateException("Lecture impossible : " + path, e);
        }
        int w = src.getWidth(), h = src.getHeight();
        BufferedImage img = new BufferedImage(w, h, BufferedImage.TYPE_INT_ARGB);
        for (int j = 0; j < h; j++) {
            boolean gray = stripGrayRows;
            for (int i = 0; i < w; i++) {
                int p = src.getRGB(i, j);
                int r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
                if ((p >>> 24) >= 24 && (Math.abs(r - g) > 18 || Math.abs(g - b) > 18)) gray = false;
            }
            for (int i = 0; i < w; i++) {
                int p = src.getRGB(i, j);
                img.setRGB(i, j, ((p >>> 24) < 24 || gray) ? 0 : p);
            }
        }
        int minX = w, minY = h, maxX = -1, maxY = -1;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                if ((img.getRGB(i, j) >>> 24) != 0) {
                    minX = Math.min(minX, i); maxX = Math.max(maxX, i);
                    minY = Math.min(minY, j); maxY = Math.max(maxY, j);
                }
        int cw = maxX - minX + 1, ch = maxY - minY + 1, size = Maze.TILE;
        double scale = Math.min((double) (size - 2) / cw, (double) (size - 2) / ch);
        int nw = (int) Math.round(cw * scale), nh = (int) Math.round(ch * scale);
        BufferedImage out = new BufferedImage(size, size, BufferedImage.TYPE_INT_ARGB);
        Graphics2D g = out.createGraphics();
        g.setRenderingHint(RenderingHints.KEY_INTERPOLATION, RenderingHints.VALUE_INTERPOLATION_BILINEAR);
        g.drawImage(img.getSubimage(minX, minY, cw, ch), (size - nw) / 2, (size - nh) / 2, nw, nh, null);
        g.dispose();
        return new ImageIcon(out);
    }
}
