#pragma once
#include <cstdint>

// Image 1 bit/pixel stockée en Flash (équivalent embarqué de javax.swing.ImageIcon).
// Lignes successives, bit de poids fort = pixel de gauche, (width+7)/8 octets par ligne.
struct Bitmap {
    uint16_t width;
    uint16_t height;
    const uint8_t* bits;

    bool pixel(int x, int y) const {
        const int stride = (width + 7) / 8;
        return (bits[y * stride + (x >> 3)] & (0x80u >> (x & 7))) != 0;
    }
};
