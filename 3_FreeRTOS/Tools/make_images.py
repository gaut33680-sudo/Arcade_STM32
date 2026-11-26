#!/usr/bin/env python3
"""
Convertit les images du projet Java Arcade en tableaux ARGB8888 constants (Flash), en reproduisant
Images.java : load() garde l'image telle quelle (Pong, Space Invaders) ; tile() recadre et centre
le dessin dans une case TILE x TILE (Pacman, fantôme).

Usage : python3 make_images.py <dossier_png> <taille_case> <sortie.hpp> <sortie.cpp>
"""
import sys

from PIL import Image


def load(path):
    return Image.open(path).convert("RGBA")


def tile(path, size, strip_gray_rows):
    src = Image.open(path).convert("RGBA")
    w, h = src.size
    px = src.load()
    for y in range(h):
        gray = strip_gray_rows
        for x in range(w):
            r, g, b, a = px[x, y]
            if a >= 24 and (abs(r - g) > 18 or abs(g - b) > 18):
                gray = False
        for x in range(w):
            if px[x, y][3] < 24 or gray:
                px[x, y] = (0, 0, 0, 0)
    crop = src.crop(src.getbbox())
    cw, ch = crop.size
    scale = min((size - 2) / cw, (size - 2) / ch)
    nw, nh = round(cw * scale), round(ch * scale)
    scaled = crop.convert("RGBa").resize((nw, nh), Image.BILINEAR).convert("RGBA")
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.paste(scaled, ((size - nw) // 2, (size - nh) // 2))
    return out


def main():
    if len(sys.argv) != 5:
        print(__doc__)
        sys.exit(1)
    src, size, out_hpp, out_cpp = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
    images = [
        ("BALL", "ball.png", load(f"{src}/ball.png")),
        ("PADDLE", "paddle.png", load(f"{src}/paddle.png")),
        ("SHIP", "sprite1.png", load(f"{src}/sprite1.png")),
        ("INVADER", "sprite2.png", load(f"{src}/sprite2.png")),
        ("SHOOT", "shoot1.png", load(f"{src}/shoot1.png")),
        ("PACMAN", "pacman.png (case)", tile(f"{src}/pacman.png", size, True)),
        ("GHOST", "ghost.png (case)", tile(f"{src}/ghost.png", size, False)),
    ]
    hpp = ["// Fichier généré par Tools/make_images.py — ne pas modifier à la main.",
           "#pragma once", '#include "Image.hpp"', "", "namespace assets {"]
    cpp = ["// Fichier généré par Tools/make_images.py — ne pas modifier à la main.",
           '#include "Images.hpp"', "", "namespace assets {", ""]
    for name, label, img in images:
        w, h = img.size
        px = img.load()
        data = [(a << 24) | (r << 16) | (g << 8) | b
                for y in range(h) for x in range(w) for (r, g, b, a) in [px[x, y]]]
        hpp.append(f"extern const Image {name};  // {label} {w}x{h}")
        cpp.append(f"static const uint32_t {name}_PX[] = {{")
        for y in range(h):
            cpp.append("    " + ", ".join(f"0x{v:08X}" for v in data[y * w:(y + 1) * w]) + ",")
        cpp.append("};")
        cpp.append(f"const Image {name} = {{ {w}, {h}, {name}_PX }};\n")
    hpp.append("}  // namespace assets")
    cpp.append("}  // namespace assets")
    open(out_hpp, "w", encoding="utf-8").write("\n".join(hpp) + "\n")
    open(out_cpp, "w", encoding="utf-8").write("\n".join(cpp) + "\n")


if __name__ == "__main__":
    main()
