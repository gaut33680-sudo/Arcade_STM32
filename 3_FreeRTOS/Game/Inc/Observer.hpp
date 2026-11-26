#pragma once

// Patron Observateur (Observer.java / Observable.java) - COMMUN aux 3 jeux.
// Sans threads, la liste d'observateurs est un simple tableau ; sans RTTI, kind() remplace
// les "instanceof Entity / Game" de View.java.
class Observable;

class Observer {
public:
    virtual void update(Observable& objet) = 0;

protected:
    ~Observer() = default;
};

class Observable {
public:
    enum class Kind : unsigned char { Entity, Game, Decor };  // Decor : labyrinthe de Pacman...

    explicit Observable(Kind kind) : kind_(kind) {}
    Kind kind() const { return kind_; }

    void add(Observer* obs) {
        if (obs != nullptr && count_ < MAX_OBSERVERS) observers_[count_++] = obs;
    }
    void remove(Observer* obs) {
        for (int i = 0; i < count_; ++i) {
            if (observers_[i] == obs) {
                observers_[i] = observers_[--count_];
                return;
            }
        }
    }
    void notifyObserver() {
        for (int i = 0; i < count_; ++i) observers_[i]->update(*this);
    }

protected:
    ~Observable() = default;

private:
    static constexpr int MAX_OBSERVERS = 2;
    Observer* observers_[MAX_OBSERVERS] = {};
    int count_ = 0;
    Kind kind_;
};
