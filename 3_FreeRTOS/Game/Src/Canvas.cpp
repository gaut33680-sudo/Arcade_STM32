#include "Canvas.hpp"

void Canvas::setClip(int x, int y, int w, int h) {
    clipX0_ = x < 0 ? 0 : x;
    clipY0_ = y < 0 ? 0 : y;
    clipX1_ = x + w > width_ ? width_ : x + w;
    clipY1_ = y + h > height_ ? height_ : y + h;
}

void Canvas::resetClip() {
    clipX0_ = 0;
    clipY0_ = 0;
    clipX1_ = width_;
    clipY1_ = height_;
}

void Canvas::clear(uint32_t color) {
    if (clearFn_ != nullptr) {
        clearFn_(pixels_, width_, height_, color);
        return;
    }
    const int n = width_ * height_;
    for (int i = 0; i < n; ++i) pixels_[i] = color;
}

void Canvas::fillRect(int x, int y, int w, int h, uint32_t color) {
    int x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    if (x0 < clipX0_) x0 = clipX0_;
    if (y0 < clipY0_) y0 = clipY0_;
    if (x1 > clipX1_) x1 = clipX1_;
    if (y1 > clipY1_) y1 = clipY1_;
    if (x0 >= x1 || y0 >= y1) return;
    uint32_t* row = pixels_ + y0 * width_;
    for (int j = y0; j < y1; ++j, row += width_) {
        for (int i = x0; i < x1; ++i) row[i] = color;
    }
}

void Canvas::fillCircle(int cx, int cy, int r, uint32_t color) {
    // disque centré sur le pixel (cx, cy) ; r2 ajusté pour un rendu rond aux petits rayons
    const int r2 = r * r + r;
    for (int dy = -r; dy <= r; ++dy) {
        int half = 0;
        while ((half + 1) * (half + 1) + dy * dy <= r2) ++half;
        fillRect(cx - half, cy + dy, 2 * half + 1, 1, color);
    }
}

void Canvas::drawImage(const Image& img, int x, int y) {
    for (int j = 0; j < img.height; ++j) {
        const int py = y + j;
        if (py < clipY0_ || py >= clipY1_) continue;
        const uint32_t* src = img.pixels + j * img.width;
        uint32_t* dst = pixels_ + py * width_;
        for (int i = 0; i < img.width; ++i) {
            const int px = x + i;
            if (px < clipX0_ || px >= clipX1_) continue;
            const uint32_t s = src[i];
            const uint32_t a = s >> 24;
            if (a == 0u) continue;
            if (a == 255u) {
                dst[px] = s;
                continue;
            }
            // mélange alpha : résultat = source * a + fond * (1 - a)
            const uint32_t d = dst[px];
            const uint32_t na = 255u - a;
            const uint32_t r = (((s >> 16) & 0xFFu) * a + ((d >> 16) & 0xFFu) * na) / 255u;
            const uint32_t g = (((s >> 8) & 0xFFu) * a + ((d >> 8) & 0xFFu) * na) / 255u;
            const uint32_t b = ((s & 0xFFu) * a + (d & 0xFFu) * na) / 255u;
            dst[px] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
}

void Canvas::drawBitmap(const Bitmap& bmp, int x, int y, int scale, uint32_t color) {
    for (int j = 0; j < bmp.height; ++j) {
        const int py = y + j * scale;
        int i = 0;
        while (i < bmp.width) {  // regroupe les pixels allumés consécutifs d'une ligne
            if (!bmp.pixel(i, j)) { ++i; continue; }
            int run = 1;
            while (i + run < bmp.width && bmp.pixel(i + run, j)) ++run;
            fillRect(x + i * scale, py, run * scale, scale, color);
            i += run;
        }
    }
}

namespace {
// Lit un caractère du texte et avance p. Les sources sont en UTF-8 (« É » = 2 octets) alors que la
// police est en Latin-1 (« É » = 1 octet, 0xC9) : on convertit. Hors Latin-1 (emoji, €...) : '?'.
char nextChar(const char*& p) {
    const uint8_t c = static_cast<uint8_t>(*p++);
    if (c < 0x80) return static_cast<char>(c);  // ASCII
    const uint8_t c2 = static_cast<uint8_t>(*p);
    if ((c == 0xC2 || c == 0xC3) && (c2 & 0xC0) == 0x80) {  // U+0080..U+00FF sur 2 octets
        ++p;
        return static_cast<char>(((c & 0x03) << 6) | (c2 & 0x3F));
    }
    while ((static_cast<uint8_t>(*p) & 0xC0) == 0x80) ++p;  // saute le reste du caractère
    return '?';
}
}  // namespace

void Canvas::drawText(const Font& font, int x, int y, const char* text, int scale, uint32_t color) {
    for (const char* p = text; *p != '\0';) {
        const char c = nextChar(p);
        if (c != ' ') drawBitmap(font.glyph(c), x, y, scale, color);
        x += font.width * scale;
    }
}

int Canvas::textWidth(const Font& font, const char* text, int scale) {
    int n = 0;
    for (const char* p = text; *p != '\0'; ++n) nextChar(p);
    return n * font.width * scale;
}

void Canvas::drawTextCentered(const Font& font, int cx, int y, const char* text, int scale, uint32_t color) {
    drawText(font, cx - textWidth(font, text, scale) / 2, y, text, scale, color);
}
