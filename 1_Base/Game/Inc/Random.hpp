#pragma once
#include <cstdint>

// Remplace Math.random() et java.util.Random : générateur xorshift32 partagé par les jeux.
class Random {
public:
    static Random& instance() { return instance_; }  // unique générateur du programme
    void mix(uint32_t entropy) {  // l'instant des actions du joueur rend les parties imprévisibles
        state_ ^= entropy * 2654435761u;
        if (state_ == 0u) state_ = 0x2545F491u;
        next();
    }
    uint32_t next() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return state_;
    }
    int nextInt(int bound) { return static_cast<int>(next() % static_cast<uint32_t>(bound)); }
    bool nextBoolean() { return (next() & 1u) != 0u; }

private:
    Random() = default;
    static Random instance_;
    uint32_t state_ = 0x2545F491u;
};
