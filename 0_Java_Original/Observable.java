// Observable.java : sujet du patron Observer (TP1) - COMMUN aux 3 jeux.
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;

public abstract class Observable {
    // CopyOnWriteArrayList : les notifications partent de plusieurs threads
    private final List<Observer> observers = new CopyOnWriteArrayList<>();

    public void add(Observer obs) {
        observers.add(obs);
    }

    public void remove(Observer obs) {
        observers.remove(obs);
    }

    public void notifyObserver() {
        for (Observer o : observers) o.update(this);
    }
}
