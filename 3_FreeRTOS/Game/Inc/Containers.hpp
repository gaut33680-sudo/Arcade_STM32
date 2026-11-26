#pragma once
#include <utility>  // std::forward
#include <new>  // placement new

// Remplaçants embarqués des collections Java (sans allocation dynamique).

// FixedList : liste de pointeurs de capacité fixe (remplace ArrayList / CopyOnWriteArrayList).
// L'ordre est conservé ; pour supprimer pendant un parcours, parcourir une copie (comme le
// faisait CopyOnWriteArrayList) : la liste se copie en une simple affectation.
template <typename T, int N>
class FixedList {
public:
    bool add(T* item) {
        if (item == nullptr || size_ >= N) return false;
        items_[size_++] = item;
        return true;
    }
    bool remove(const T* item) {
        for (int i = 0; i < size_; ++i) {
            if (items_[i] == item) {
                for (int j = i; j < size_ - 1; ++j) items_[j] = items_[j + 1];
                --size_;
                return true;
            }
        }
        return false;
    }
    bool contains(const T* item) const {
        for (int i = 0; i < size_; ++i) {
            if (items_[i] == item) return true;
        }
        return false;
    }
    void clear() { size_ = 0; }
    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    T* operator[](int i) const { return items_[i]; }
    T* const* begin() const { return items_; }
    T* const* end() const { return items_ + size_; }

private:
    T* items_[N] = {};
    int size_ = 0;
};

// Pool : réserve de N emplacements pour des objets créés et détruits en cours de partie
// (remplace "new Bullet(...)" / ramasse-miettes). create() renvoie nullptr si la réserve est pleine.
template <typename T, int N>
class Pool {
public:
    Pool() = default;
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;
    ~Pool() {
        for (int i = 0; i < N; ++i) {
            if (used_[i]) slot(i)->T::~T();
        }
    }

    template <typename... Args>
    T* create(Args&&... args) {  // arguments transmis tels quels (références comprises)
        for (int i = 0; i < N; ++i) {
            if (!used_[i]) {
                used_[i] = true;
                return new (storage_[i]) T(std::forward<Args>(args)...);
            }
        }
        return nullptr;
    }

    void destroy(T* obj) {
        for (int i = 0; i < N; ++i) {
            if (used_[i] && slot(i) == obj) {
                obj->T::~T();
                used_[i] = false;
                return;
            }
        }
    }

private:
    T* slot(int i) { return reinterpret_cast<T*>(storage_[i]); }

    alignas(T) unsigned char storage_[N][sizeof(T)];
    bool used_[N] = {};
};
