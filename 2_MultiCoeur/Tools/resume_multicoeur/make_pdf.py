#!/usr/bin/env python3
"""PDF résumé : Arcade STM32, version double cœur."""
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.fonts import addMapping
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import cm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (CondPageBreak, Image, KeepTogether, Paragraph, Preformatted, SimpleDocTemplate,
                                Spacer, Table, TableStyle)

OUT = "Arcade_multicoeur_resume.pdf"
D = "/usr/share/fonts/truetype/dejavu/"
for name, f in [("DV", "DejaVuSans.ttf"), ("DV-B", "DejaVuSans-Bold.ttf"), ("DV-I", "DejaVuSans-Oblique.ttf"),
                ("DV-BI", "DejaVuSans-BoldOblique.ttf"), ("DVM", "DejaVuSansMono.ttf"), ("DVM-B", "DejaVuSansMono-Bold.ttf")]:
    pdfmetrics.registerFont(TTFont(name, D + f))
for b, i, n in [(0, 0, "DV"), (1, 0, "DV-B"), (0, 1, "DV-I"), (1, 1, "DV-BI")]:
    addMapping("DV", b, i, n)
for b, i, n in [(0, 0, "DVM"), (1, 0, "DVM-B"), (0, 1, "DVM"), (1, 1, "DVM-B")]:
    addMapping("DVM", b, i, n)

NAVY = colors.HexColor("#1F3B73")
INK = colors.HexColor("#222222")
MUTED = colors.HexColor("#5A6270")
HEAD_BG = colors.HexColor("#DDE6F5")
GRID = colors.HexColor("#B4BCCB")
CODE_BG = colors.HexColor("#F4F6FA")
M4_BG = colors.HexColor("#EAF4E1")
M7_BG = colors.HexColor("#E3F4F0")
SH_BG = colors.HexColor("#FFF6D6")

body = ParagraphStyle("body", fontName="DV", fontSize=9.5, leading=13.4, textColor=INK, spaceAfter=5)
small = ParagraphStyle("small", parent=body, fontSize=8.3, leading=11, textColor=MUTED, spaceAfter=2)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=2, spaceAfter=8)
bullet = ParagraphStyle("bullet", parent=body, leftIndent=13, bulletIndent=2, spaceAfter=2.5)
h1 = ParagraphStyle("h1", fontName="DV-B", fontSize=13.5, leading=17, textColor=NAVY, spaceBefore=10, spaceAfter=5)
title = ParagraphStyle("title", fontName="DV-B", fontSize=22, leading=27, textColor=NAVY, spaceAfter=3)
subtitle = ParagraphStyle("subtitle", fontName="DV", fontSize=11.5, leading=16, textColor=MUTED, spaceAfter=10)
cell = ParagraphStyle("cell", parent=body, fontSize=8.4, leading=11, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="DV-B")
code = ParagraphStyle("code", fontName="DVM", fontSize=7.9, leading=10.2, textColor=INK)

W = A4[0] - 4 * cm


def P(t, s=body):
    return Paragraph(t, s)


def M(t):  # code en ligne
    return f"<font face='DVM'>{t}</font>"


def bullets(items):
    return [Paragraph(t, bullet, bulletText="•") for t in items]


def table(rows, widths, header=True, bgs=None):
    data = [[c if not isinstance(c, str) else Paragraph(c, cellb if (header and r == 0) else cell) for c in row]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("GRID", (0, 0), (-1, -1), 0.5, GRID), ("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5),
          ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 3.5)]
    if header:
        st.append(("BACKGROUND", (0, 0), (-1, 0), HEAD_BG))
    for (c0, r0, c1, r1, color) in (bgs or []):
        st.append(("BACKGROUND", (c0, r0), (c1, r1), color))
    t.setStyle(TableStyle(st))
    return t


def codeblock(text):
    t = Table([[Preformatted(text, code)]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), CODE_BG), ("BOX", (0, 0), (-1, -1), 0.5, GRID),
                           ("LEFTPADDING", (0, 0), (-1, -1), 8), ("TOPPADDING", (0, 0), (-1, -1), 5),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 5)]))
    return KeepTogether([t, Spacer(1, 6)])


def box(title_text, lines, bg, bar):
    content = [Paragraph(f"<b>{title_text}</b>", ParagraphStyle("bt", parent=body, spaceAfter=2))]
    content += [Paragraph(x, ParagraphStyle("bi", parent=body, spaceAfter=1.5), bulletText="•") for x in lines]
    t = Table([[content]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), bg), ("LINEBEFORE", (0, 0), (0, -1), 4, bar),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 6), ("BOTTOMPADDING", (0, 0), (-1, -1), 6)]))
    return KeepTogether([Spacer(1, 3), t, Spacer(1, 7)])


def img(path, width):
    w, h = PILImage.open(path).size
    return Image(path, width=width, height=width * h / w)


def footer(canvas, doc):
    canvas.saveState()
    canvas.setStrokeColor(GRID)
    canvas.setLineWidth(0.5)
    canvas.line(2 * cm, 1.5 * cm, A4[0] - 2 * cm, 1.5 * cm)
    canvas.setFont("DV", 8)
    canvas.setFillColor(MUTED)
    canvas.drawString(2 * cm, 1.05 * cm, "Arcade STM32H747I-DISCO — version double cœur (résumé)")
    canvas.drawRightString(A4[0] - 2 * cm, 1.05 * cm, f"page {doc.page}")
    canvas.restoreState()


def build():
    doc = SimpleDocTemplate(OUT, pagesize=A4, leftMargin=2 * cm, rightMargin=2 * cm, topMargin=1.8 * cm,
                            bottomMargin=2 * cm, title="Arcade STM32 — version double cœur (résumé)",
                            author="Gauthier", subject="Utilisation des deux cœurs du STM32H747")
    s = []
    s += [P("Arcade : la version double cœur", title),
          P("Pong, Space Invaders et Pacman sur les deux processeurs de la STM32H747I-DISCO", subtitle)]
    s.append(P("Le STM32H747 contient <b>deux processeurs</b> : un Cortex-M7 à 400 MHz et un Cortex-M4 (200 MHz "
               "ici). Dans la première version, seul le M7 travaillait et le M4 dormait. Dans celle-ci, "
               "<b>le M4 fait tourner le jeu et le M7 s'occupe de l'affichage</b>. Ils travaillent en même temps "
               "et ne se transmettent qu'une chose : une <b>Scene</b>, la « photo » de ce qu'il faut afficher."))
    s.append(img("arch.png", W))
    s.append(P("Figure 1. Le modèle et le contrôleur sont sur le M4, le dessin sur le M7. Entre les deux, une "
               "mémoire que les deux cœurs peuvent lire, protégée par un verrou matériel.", caption))

    s.append(P("1. Qui fait quoi", h1))
    s.append(table([
        ["", "Cortex-M4 : le jeu", "Cortex-M7 : l'affichage"],
        ["Rôle", "Lire le joystick, faire avancer la partie, publier une Scene à chaque changement",
         "Toutes les 16 ms : récupérer la dernière Scene et la dessiner à l'écran"],
        ["Classes", f"{M('Controller')}, {M('GameFactory')}, tout le modèle ({M('Game')}, {M('Pong')}, "
                    f"{M('Spaceinvaders')}, {M('PacmanGame')}...), {M('View')} (observateur), {M('ArcadeM4')}",
         f"{M('Renderer')}, {M('Canvas')}, {M('Font')}, {M('ArcadeM7')}"],
        ["Matériel", "Joystick, bouton WAKEUP, LED bleue", "Écran (LTDC, DSI), SDRAM, DMA2D"],
        ["Mémoire", "Flash banque 2 (0x0810 0000) : 30 Ko de Flash, 7 Ko de RAM",
         "Flash banque 1 (0x0800 0000) : 53 Ko de Flash, 3 Ko de RAM"],
    ], [2.3 * cm, (W - 2.3 * cm) / 2, (W - 2.3 * cm) / 2],
        bgs=[(1, 1, 1, -1, M4_BG), (2, 1, 2, -1, M7_BG)]))
    s.append(Spacer(1, 6))
    s.append(P("Point important : <b>le modèle n'a pas changé</b>. Pong, Space Invaders, Pacman, Entity, Game et "
               "le contrôleur sont identiques. Seule la vue a été <b>coupée en deux</b> : la partie qui observe le "
               "modèle reste sur le M4, la partie qui dessine part sur le M7. Le MVC devient visible jusque dans "
               "le matériel."))

    # ------------------------------------------------------------------ 2. la Scene
    s.append(CondPageBreak(8 * cm))
    s.append(P("2. La Scene : ce qui passe d'un cœur à l'autre", h1))
    s.append(P(f"Le M7 ne peut pas lire les objets du jeu : ils sont dans la mémoire du M4, pleins de pointeurs "
               f"et de méthodes virtuelles. Le M4 lui envoie donc une <b>structure de données simple</b>, "
               f"définie dans {M('Scene.hpp')} et compilée dans les deux programmes :"))
    s += bullets([
        f"menu affiché ou partie, jeu sélectionné, état ({M('READY')}, {M('PAUSE')}...), score, vies, couleur de fond ;",
        f"jusqu'à 40 sprites ({M('x')}, {M('y')}, <b>numéro</b> d'image : un pointeur n'aurait pas de sens pour "
        f"l'autre cœur, qui a sa propre copie des images) ;",
        f"le labyrinthe de Pacman (21 × 19 cases), ce qui remplace l'ancienne {M('paintBackground()')} du modèle.",
    ])
    s.append(P(f"Au total, <b>664 octets</b>, rangés avec un numéro de {M('version')} au début de la "
               f"<b>SRAM4</b> (0x3800 0000), une mémoire accessible aux deux cœurs. Le M4 augmente ce numéro à "
               f"chaque publication, et le M7 ne redessine que s'il a changé."))

    # ------------------------------------------------------------------ 3. le verrou
    s.append(CondPageBreak(9 * cm))
    s.append(P("3. Le verrou : le retour de synchronized, en matériel", h1))
    s.append(P("Si le M7 lisait la Scene pendant que le M4 est en train de l'écrire, il pourrait afficher un mélange "
               "de l'ancienne et de la nouvelle image. La version simple n'avait plus besoin de "
               f"{M('synchronized')}, puisque tout s'exécutait l'un après l'autre. Ici, deux processeurs tournent "
               "vraiment en même temps : le verrou revient."))
    s.append(P(f"Le STM32H747 possède 32 <b>sémaphores matériels</b> (HSEM). Le n°1 sert de verrou : un seul cœur "
               f"peut le posséder à la fois, et le matériel retient lequel."))
    s.append(codeblock(
        "void ipc::lock() {                                   // Ipc_stm32.cpp (compilé pour les 2 cœurs)\n"
        "    while (HAL_HSEM_FastTake(HSEM_SCENE) != HAL_OK) {}  // déjà pris par l'autre cœur ? on réessaie\n"
        "    __DMB();    // barrière : aucune lecture de la Scene ne passe avant la prise du verrou\n"
        "}\n"
        "void ipc::unlock() {\n"
        "    __DMB();    // barrière : toutes les écritures sont faites avant de rendre le verrou\n"
        "    HAL_HSEM_Release(HSEM_SCENE, 0);\n"
        "}"))
    s.append(P("<b>La règle : garder le verrou le moins longtemps possible.</b> Chaque cœur fait son travail long en "
               "dehors du verrou, et ne le prend que pour une simple copie :"))
    s.append(table([
        ["Cortex-M4 (ArcadeM4::publish)", "Cortex-M7 (ArcadeM7::step)"],
        ["1. prépare la photo dans sa propre mémoire (hors verrou)",
         "1. sous verrou : si la version a changé, copie la Scene dans sa propre mémoire"],
        ["2. sous verrou : copie la photo en SRAM4, version + 1",
         "2. hors verrou : dessine sa copie (le plus long), pendant que le M4 continue de jouer"],
    ], [W / 2, W / 2], bgs=[(0, 1, 0, -1, M4_BG), (1, 1, 1, -1, M7_BG)]))
    s.append(Spacer(1, 6))
    s.append(img("timeline.png", W * 0.94))
    s.append(P("Figure 2. Les deux cœurs travaillent en parallèle ; ils ne s'attendent que pendant les courtes "
               "copies sous verrou (en jaune).", caption))

    # ------------------------------------------------------------------ 4. démarrage
    s.append(CondPageBreak(7 * cm))
    s.append(P("4. Le démarrage des deux cœurs", h1))
    s.append(P("Les deux cœurs démarrent en même temps, mais un seul doit configurer la carte. On suit la séquence "
               "habituelle des projets double cœur de ST :"))
    s.append(table([
        ["", "Cortex-M7 (Core/Src/main.c)", "Cortex-M4 (CM4/main_cm4.c)"],
        ["1", "attend que le M4 dorme", "s'endort aussitôt (mode STOP), en attendant le sémaphore n°0"],
        ["2", "configure le MPU, les caches, les horloges (400 MHz) et toutes les broches", "dort"],
        ["3", "remet la Scene partagée à zéro, puis libère le sémaphore n°0", "se réveille"],
        ["4", f"lance l'affichage : {M('Arcade_Main()')}", f"lance le jeu : {M('Arcade_MainM4()')}"],
    ], [0.6 * cm, (W - 0.6 * cm) / 2, (W - 0.6 * cm) / 2],
        bgs=[(1, 1, 1, -1, M7_BG), (2, 1, 2, -1, M4_BG)]))
    s.append(Spacer(1, 6))
    s.append(box("Sur la carte, les LED disent ce qui se passe", [
        "<b>verte allumée</b> : le M7 a démarré ;",
        "<b>bleue qui clignote</b> une fois par seconde : le M4 fait tourner le jeu ;",
        "<b>rouge allumée</b> : le M4 ne s'est pas réveillé (ou l'écran n'est pas détecté). L'écran affiche "
        "alors « Démarrage du Cortex-M4... » tant qu'aucune Scene n'est arrivée.",
    ], colors.HexColor("#EEF3FB"), colors.HexColor("#5B7DB8")))

    # ------------------------------------------------------------------ 5. pièges
    s.append(CondPageBreak(8 * cm))
    s.append(P("5. Les pièges du multicœur et leur parade", h1))
    s.append(table([
        ["Piège", "Parade dans le code"],
        ["Les deux cœurs accèdent à la Scene en même temps",
         "Verrou HSEM n°1, gardé seulement pendant la copie"],
        ["Le M7 a un cache de données : il pourrait relire une vieille copie de la Scene sans voir les "
         "écritures du M4", "MPU, région 2 : la SRAM4 est déclarée <b>non cacheable</b> (le M4 n'a pas de "
                            "cache de données)"],
        ["Le processeur peut réordonner ses accès à la mémoire", f"Barrières {M('__DMB()')} autour du verrou"],
        ["Les deux programmes doivent placer la Scene à la même adresse",
         f"Section {M('.shared')} à 0x3800 0000 dans les deux scripts {M('.ld')}, vérifiée par un {M('ASSERT')}"],
        ["Les deux programmes doivent voir la même structure",
         f"Un seul fichier {M('Scene.hpp')}, et {M('static_assert(sizeof(Scene) == 664)')}"],
        ["Configurer un même port GPIO depuis les deux cœurs à la fois peut corrompre ses registres",
         "Le M7 configure toutes les broches avant de réveiller le M4, qui ne fait ensuite que les lire"],
        ["La mémoire partagée n'est pas initialisée au démarrage",
         "Le M7 la remet à zéro avant de réveiller le M4"],
    ], [W * 0.5, W * 0.5]))

    # ------------------------------------------------------------------ 6. tests
    s.append(CondPageBreak(6 * cm))
    s.append(P("6. Tester sans la carte", h1))
    s += bullets([
        f"<b>Test séquentiel</b> ({M('make -C Tests -f tests.mk run')}) : à chaque milliseconde, le programme du M4 "
        f"puis celui du M7. Les 31 vérifications de la version simple sont reprises, plus 8 propres au double cœur "
        f"(écran d'attente, Scene reçue identique à la vue du M4...). <b>39 vérifications, 0 échec.</b>",
        f"<b>Test avec deux vrais threads</b> ({M('threads')}) : le M4 et le M7 tournent vraiment en même temps, "
        f"sous <b>ThreadSanitizer</b>, un outil qui signale toute donnée lue et écrite en même temps sans "
        f"protection. <b>Aucune alerte.</b>",
        f"<b>Contre-épreuve</b> ({M('race')}) : on désactive le verrou, et ThreadSanitizer signale aussitôt la "
        f"course : le M4 écrit {M('version')} (ArcadeM4.cpp, ligne 32) pendant que le M7 la lit "
        f"(ArcadeM7.cpp, ligne 29). Le test prouve donc que le verrou est indispensable.",
    ])
    s.append(P("Les deux programmes compilent sans avertissement et se flashent comme avant, avec "
               f"{M('Binaries/Arcade.hex')}, qui contient les deux. Cette version <b>n'a pas encore été essayée "
               "sur la carte</b> : au premier essai, regarde d'abord les LED.", body))
    doc.build(s, onFirstPage=footer, onLaterPages=footer)


if __name__ == "__main__":
    build()
