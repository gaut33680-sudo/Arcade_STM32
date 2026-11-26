#pragma once
#include <cstdint>
#include "Bitmap.hpp"

// Police bitmap à chasse fixe : un glyphe = un Bitmap de width x height.
struct Font {
    uint8_t width;
    uint8_t height;
    uint8_t first;   // premier code ASCII présent
    uint8_t last;    // dernier code ASCII présent
    const uint8_t* bits;

    Bitmap glyph(char c) const {
        uint8_t code = static_cast<uint8_t>(c);
        if (code < first || code > last) code = '?';
        const int bytesPerGlyph = ((width + 7) / 8) * height;
        return Bitmap{ width, height, bits + (code - first) * bytesPerGlyph };
    }
};

namespace assets {
extern const Font FONT;
}
