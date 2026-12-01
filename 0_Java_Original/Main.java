// Main.java : point d'entrée. La vue affiche le menu ; le contrôleur lance le jeu choisi.
import javax.swing.SwingUtilities;

public class Main {
    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> new Controller(new View()));
    }
}
