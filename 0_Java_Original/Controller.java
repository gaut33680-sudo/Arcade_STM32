// Controller.java : contrôleur du MVC (TP1, partie III) - COMMUN aux 3 jeux.
// Il ne connaît que Game (abstrait) : le clavier est traduit en appels génériques
// moveLeft() / moveRight() / moveUp() / moveDown() / action(), chaque jeu les interprète à sa façon.
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.KeyEvent;
import java.awt.event.KeyListener;

public class Controller implements KeyListener, ActionListener {
    private final View view;
    private final GameFactory factory = new GameFactory();
    private Game game;                                  // null tant qu'aucune partie n'est lancée

    public Controller(View view) {
        this.view = view;
        view.addListeners(this);
    }

    /** Arrête la partie en cours (threads compris) et détache la vue. */
    private void stopCurrent() {
        if (game != null) {
            game.stop();
            game.detach(view);
            game = null;
        }
    }

    /** (Re)démarre une partie du type donné : l'instanciation est déléguée à la fabrique. */
    private void newGame(TypeGame type) {
        stopCurrent();
        game = factory.createGame(type);
        view.setGame(game);
        game.attach(view);
        game.refresh();
        game.start();
        view.getPlayButton().setText("Restart");
    }

    @Override
    public void actionPerformed(ActionEvent event) {
        switch (event.getActionCommand()) {
            case "play":
                newGame(view.getTypeGame());
                break;
            case "pause":
                if (game != null) game.togglePlayPause();
                break;
            case "select":                              // changement de jeu dans la liste
                stopCurrent();
                view.showMenu();
                break;
            default:
                break;
        }
        view.requestGameFocus();                        // indispensable pour le clavier
    }

    @Override
    public void keyPressed(KeyEvent kev) {
        if (game == null) return;
        int code = kev.getKeyCode();
        if (code == KeyEvent.VK_P) { game.togglePlayPause(); return; }
        if (code == KeyEvent.VK_R) { newGame(view.getTypeGame()); return; }
        if (code == KeyEvent.VK_ENTER) {
            if (game.isOver()) newGame(view.getTypeGame());
            return;
        }
        if (game.isPause() || game.isOver()) return;    // pas de commande en pause ou en fin de partie

        switch (code) {
            case KeyEvent.VK_LEFT: case KeyEvent.VK_Q: case KeyEvent.VK_A:
                game.moveLeft();
                break;
            case KeyEvent.VK_RIGHT: case KeyEvent.VK_D:
                game.moveRight();
                break;
            case KeyEvent.VK_UP: case KeyEvent.VK_Z: case KeyEvent.VK_W:
                game.moveUp();
                break;
            case KeyEvent.VK_DOWN: case KeyEvent.VK_S:
                game.moveDown();
                break;
            case KeyEvent.VK_SPACE:
                game.action();
                break;
            default:
                break;
        }
    }

    @Override public void keyReleased(KeyEvent kev) { }
    @Override public void keyTyped(KeyEvent kev) { }
}
