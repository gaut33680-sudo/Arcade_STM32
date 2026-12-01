// GameFactory.java : patron Fabrique (TP3). Le contrôleur ne connaît que Game et TypeGame.
public class GameFactory {
    public Game createGame(TypeGame type) {
        switch (type) {
            case PONG:          return new Pong();
            case SPACEINVADERS: return new Spaceinvaders();
            case PACMAN:        return new PacmanGame();
            default: throw new IllegalArgumentException("Jeu inconnu : " + type);
        }
    }
}
