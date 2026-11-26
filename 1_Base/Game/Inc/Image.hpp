#pragma once
#include <cstdint>

// Image couleur ARGB8888 stockée en Flash (équivalent embarqué d'un ImageIcon).
// Les sprites du Pacman sont en couleur (jaune, fantômes teintés, yeux blancs) :
// on garde donc 32 bits par pixel, avec la transparence (canal alpha).
struct Image {
    uint16_t width;
    uint16_t height;
    const uint32_t* pixels;
};
