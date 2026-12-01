// TypeGame.java : liste des jeux proposés par le menu (utilisée par la fabrique GameFactory).
public enum TypeGame {
    PONG("Pong", "<b>Pong</b><br>Keep the ball in play: 5 rebounds to win.<br><br>"
            + "&larr; / &rarr; : move the paddle"),
    SPACEINVADERS("Space Invaders", "<b>Space Invaders</b><br>Destroy all the invaders.<br><br>"
            + "&larr; / &rarr; : move &nbsp; SPACE : fire"),
    PACMAN("Pacman", "<b>Pacman</b><br>Eat every pellet, avoid the ghosts.<br><br>"
            + "Arrows / ZQSD : move");

    private final String label;
    private final String help;

    TypeGame(String label, String help) {
        this.label = label;
        this.help = help;
    }

    public String getHelp() { return help; }

    @Override
    public String toString() { return label; }   // texte affiché dans la liste déroulante
}
