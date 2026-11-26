#!/usr/bin/env python3
"""
Génère une police bitmap 1 bit/pixel (ASCII 32..126) à partir d'une police TrueType
à chasse fixe, pour afficher du texte sans dépendre de Utilities/Fonts de ST.

Usage :
  python3 make_font.py <police.ttf> <taille_pt> <largeur_cellule> <hauteur_cellule> <sortie.cpp> [dernier_code]
dernier_code : 126 (ASCII, défaut) ou 255 (Latin-1 : é, è, ê, à, ç...). Dans le code C++,
un caractère accentué s'écrit alors avec son code Latin-1, ex. "PR\xCA" "T !" pour « PRÊT ! ».
Exemple :
  python3 make_font.py DejaVuSansMono-Bold.ttf 17 11 20 ../Game/Src/Font.cpp 255
"""
import sys

from PIL import Image, ImageDraw, ImageFont

FIRST = 32


def main():
    if len(sys.argv) not in (6, 7):
        print(__doc__)
        sys.exit(1)
    ttf, size, cw, ch, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
    LAST = int(sys.argv[6]) if len(sys.argv) == 7 else 126
    font = ImageFont.truetype(ttf, size)
    # Centrage vertical : on cale l'encre de tous les glyphes (accents/jambages compris) dans la cellule
    boxes = [font.getbbox(chr(c)) for c in range(FIRST, LAST + 1) if not 127 <= c < 160 and chr(c).strip()]
    ink_top = min(b[1] for b in boxes)
    ink_bottom = max(b[3] for b in boxes)
    top = (ch - (ink_bottom - ink_top)) // 2 - ink_top
    stride = (cw + 7) // 8

    lines = [
        "// Fichier généré par Tools/make_font.py — ne pas modifier à la main.",
        f"// Police : {ttf.split('/')[-1]} {size} pt, cellule {cw}x{ch} px, ASCII {FIRST}..{LAST}.",
        '#include "Font.hpp"',
        "",
        "namespace assets {",
        "",
        "static const uint8_t FONT_BITS[] = {",
    ]
    for code in range(FIRST, LAST + 1):
        img = Image.new("L", (cw, ch), 0)
        d = ImageDraw.Draw(img)
        adv = font.getlength(chr(code))
        x = int(round((cw - adv) / 2))
        if not 127 <= code < 160:  # codes de contrôle : glyphe vide
            d.text((x, top), chr(code), font=font, fill=255)
        px = img.load()
        rows = []
        for y in range(ch):
            row = bytearray(stride)
            for xx in range(cw):
                if px[xx, y] >= 110:
                    row[xx // 8] |= 0x80 >> (xx % 8)
            rows.append(row)
        label = chr(code) if 32 < code < 127 and code != 92 else f"#{code}"
        lines.append(f"    // '{label}' (0x{code:02X})")
        lines.append("    " + ", ".join(f"0x{b:02X}" for r in rows for b in r) + ",")
    lines += [
        "};",
        "",
        f"const Font FONT = {{ {cw}, {ch}, {FIRST}, {LAST}, FONT_BITS }};",
        "",
        "}  // namespace assets",
        "",
    ]
    with open(out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
