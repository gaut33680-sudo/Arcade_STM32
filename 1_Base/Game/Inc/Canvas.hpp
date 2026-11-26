#pragma once
#include <cstdint>
#include "Bitmap.hpp"
#include "Font.hpp"
#include "Image.hpp"

// Petite bibliothèque de dessin dans un framebuffer ARGB8888 (1 pixel = 1 uint32_t).
// Indépendante du matériel : même code sur la carte (SDRAM) et sur PC (simulation).
class Canvas {
public:
    // Remplissage accéléré optionnel (DMA2D sur STM32) pour l'effacement complet.
    using ClearFn = void (*)(uint32_t* pixels, int width, int height, uint32_t color);

    Canvas(uint32_t* pixels, int width, int height, ClearFn clearFn = nullptr)
        : pixels_(pixels), width_(width), height_(height), clearFn_(clearFn),
          clipX0_(0), clipY0_(0), clipX1_(width), clipY1_(height) {}

    int width() const { return width_; }
    int height() const { return height_; }

    // Zone de découpage : rien n'est dessiné en dehors (équivalent du clip d'un JPanel)
    void setClip(int x, int y, int w, int h);
    void resetClip();

    void clear(uint32_t color);
    void fillRect(int x, int y, int w, int h, uint32_t color);
    void fillCircle(int cx, int cy, int r, uint32_t color);
    // Image couleur avec transparence (mélange alpha avec le fond)
    void drawImage(const Image& img, int x, int y);
    // Pixels "allumés" d'un bitmap 1 bit, agrandis d'un facteur scale
    void drawBitmap(const Bitmap& bmp, int x, int y, int scale, uint32_t color);
    void drawText(const Font& font, int x, int y, const char* text, int scale, uint32_t color);
    // Texte centré horizontalement autour de cx
    void drawTextCentered(const Font& font, int cx, int y, const char* text, int scale, uint32_t color);
    static int textWidth(const Font& font, const char* text, int scale);

private:
    uint32_t* pixels_;
    int width_;
    int height_;
    ClearFn clearFn_;
    int clipX0_, clipY0_, clipX1_, clipY1_;
};
