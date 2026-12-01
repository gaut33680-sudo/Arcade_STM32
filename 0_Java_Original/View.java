// View.java : la vue (Swing) - COMMUNE aux 3 jeux. Observer du modèle : un JLabel par entité
// (table Entity -> JLabel, TP1 partie V). Le fond du jeu est dessiné par le jeu lui-même
// (Game.paintBackground), ce qui permet d'afficher le labyrinthe de Pacman sans code spécifique ici.
import java.awt.BorderLayout;
import java.awt.Color;
import java.awt.Dimension;
import java.awt.FlowLayout;
import java.awt.Font;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.GridLayout;
import java.util.Hashtable;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;
import javax.swing.SwingUtilities;

public class View implements Observer {
    private static final int MENU_SIZE = 400;

    private final JFrame frame = new JFrame("Arcade");
    private final GamePanel panel = new GamePanel();
    private final JComboBox<TypeGame> gameSelector = new JComboBox<>(TypeGame.values());
    private final JButton playButton = new JButton("Play");
    private final JButton pauseButton = new JButton("Pause");
    private final JLabel scoreLabel = new JLabel("Score : 0");
    private final JLabel livesLabel = new JLabel();
    private final JLabel statusLabel = new JLabel("", SwingConstants.CENTER);   // READY / PAUSE / GAME OVER...
    private final JLabel menuLabel = new JLabel("", SwingConstants.CENTER);     // aide affichée dans le menu
    private final Hashtable<Entity, JLabel> table = new Hashtable<>();
    private volatile Game current;
    private volatile int generation;                 // écarte les notifications d'une ancienne partie

    public View() {
        statusLabel.setOpaque(true);
        statusLabel.setBackground(Color.BLACK);
        statusLabel.setForeground(new Color(255, 221, 0));
        statusLabel.setFont(new Font("Dialog", Font.BOLD, 26));
        statusLabel.setVisible(false);

        menuLabel.setForeground(Color.WHITE);
        menuLabel.setFont(new Font("Dialog", Font.PLAIN, 16));

        panel.setLayout(null);
        panel.add(statusLabel);                      // premier composant = au-dessus des autres
        panel.add(menuLabel);

        for (JLabel l : new JLabel[] { scoreLabel, livesLabel }) l.setFont(new Font("Dialog", Font.BOLD, 15));
        gameSelector.setFocusable(false);            // le clavier reste capté par la fenêtre
        playButton.setFocusable(false);
        pauseButton.setFocusable(false);
        playButton.setActionCommand("play");
        pauseButton.setActionCommand("pause");
        gameSelector.setActionCommand("select");
        pauseButton.setEnabled(false);

        JPanel menuBar = new JPanel(new FlowLayout(FlowLayout.CENTER, 10, 6));
        menuBar.add(gameSelector);
        menuBar.add(playButton);
        menuBar.add(pauseButton);
        JPanel hud = new JPanel(new FlowLayout(FlowLayout.CENTER, 24, 2));
        hud.add(scoreLabel);
        hud.add(livesLabel);
        JPanel top = new JPanel(new GridLayout(2, 1));
        top.add(menuBar);
        top.add(hud);

        frame.add(top, BorderLayout.NORTH);
        frame.add(panel, BorderLayout.CENTER);
        showMenu();
        frame.setResizable(false);
        frame.setLocationRelativeTo(null);
        frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        frame.setVisible(true);
    }

    /** Le contrôleur est l'écouteur du clavier et des boutons de la vue (délégation). */
    public void addListeners(Controller controller) {
        frame.addKeyListener(controller);
        gameSelector.addActionListener(controller);
        playButton.addActionListener(controller);
        pauseButton.addActionListener(controller);
        frame.requestFocus();
    }

    public void requestGameFocus() {
        frame.requestFocus();
    }

    public TypeGame getTypeGame() {
        return (TypeGame) gameSelector.getSelectedItem();
    }

    public JComboBox<TypeGame> getGameSelector() { return gameSelector; }
    public JButton getPlayButton() { return playButton; }
    public JButton getPauseButton() { return pauseButton; }

    /** Écran de menu : plus de jeu, zone de jeu par défaut + aide du jeu sélectionné. */
    public void showMenu() {
        reset();
        current = null;
        resizePanel(MENU_SIZE, MENU_SIZE);
        menuLabel.setText("<html><div style='text-align:center'>" + getTypeGame().getHelp()
                + "<br><br><font size=4>Choose a game, then click Play</font></div></html>");
        menuLabel.setBounds(20, 100, MENU_SIZE - 40, 200);
        menuLabel.setVisible(true);
        scoreLabel.setText("Score : 0");
        livesLabel.setText("");
        playButton.setText("Play");
        pauseButton.setText("Pause");
        pauseButton.setEnabled(false);
        panel.repaint();
    }

    /** Affiche un jeu : taille de la zone de jeu adaptée à ce jeu. */
    public void setGame(Game g) {
        reset();
        current = g;
        menuLabel.setVisible(false);
        resizePanel(g.getWidth(), g.getHeight());
        int w = Math.min(g.getWidth() - 40, 320);
        statusLabel.setBounds((g.getWidth() - w) / 2, (g.getHeight() - 90) / 2, w, 90);
        panel.repaint();
    }

    private void resizePanel(int w, int h) {
        panel.setPreferredSize(new Dimension(w, h));
        frame.pack();
    }

    /** Efface les entités affichées (nouvelle partie). */
    private void reset() {
        generation++;
        for (JLabel l : table.values()) panel.remove(l);
        table.clear();
        statusLabel.setVisible(false);
    }

    /** Appelée par les threads du jeu : la mise à jour Swing est renvoyée au thread d'affichage. */
    @Override
    public void update(Observable obs) {
        if (SwingUtilities.isEventDispatchThread()) {
            refresh(obs);
        } else {
            final int gen = generation;
            SwingUtilities.invokeLater(() -> {
                if (gen == generation) refresh(obs);
            });
        }
    }

    private void refresh(Observable obs) {
        if (obs instanceof Entity) updateEntity((Entity) obs);
        else if (obs instanceof Game) updateGame((Game) obs);
        else panel.repaint();                        // décor modifié (ex. gomme mangée)
    }

    private void updateEntity(Entity e) {
        JLabel jlabel = table.get(e);
        if (!e.isalive()) {
            if (jlabel != null) {
                panel.remove(jlabel);
                table.remove(e);
                panel.repaint();
            }
            return;
        }
        if (jlabel == null) {
            jlabel = new JLabel(e.getimage());
            table.put(e, jlabel);
            panel.add(jlabel);
        }
        jlabel.setBounds(e.getX(), e.getY(), e.sizeX(), e.sizeY());
    }

    private void updateGame(Game g) {
        scoreLabel.setText("Score : " + g.getScore());
        StringBuilder hearts = new StringBuilder();
        for (int i = 0; i < g.getLives(); i++) hearts.append("● ");
        livesLabel.setText("<html>Lives : <font color='#d02020'>" + hearts + "</font></html>");

        GameState s = g.getState();
        pauseButton.setText(s == GameState.PAUSE ? "Resume" : "Pause");
        pauseButton.setEnabled(s == GameState.PLAY || s == GameState.PAUSE);
        switch (s) {
            case READY: showStatus("READY !"); break;
            case PAUSE: showStatus("PAUSE"); break;
            case LOST:  showStatus("GAME OVER<br><font size=4>Enter to replay</font>"); break;
            case WIN:   showStatus("YOU WIN !<br><font size=4>Enter to replay</font>"); break;
            default:    statusLabel.setVisible(false); break;
        }
    }

    private void showStatus(String html) {
        statusLabel.setText("<html><div style='text-align:center'>" + html + "</div></html>");
        statusLabel.setVisible(true);
    }

    /** Panneau de jeu : peint le fond puis le décor du jeu courant (les entités sont des JLabel). */
    private class GamePanel extends JPanel {
        @Override
        protected void paintComponent(Graphics g) {
            super.paintComponent(g);
            Game game = current;
            g.setColor(game == null ? new Color(30, 30, 40) : game.getBackgroundColor());
            g.fillRect(0, 0, getWidth(), getHeight());
            if (game != null) game.paintBackground((Graphics2D) g);
        }
    }
}
