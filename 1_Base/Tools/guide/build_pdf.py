#!/usr/bin/env python3
"""Génère le guide PDF « Comprendre le projet Arcade STM32 »."""
from pypdf import PdfReader, PdfWriter, Transformation
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4, landscape
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import cm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, CondPageBreak, Flowable, Frame, Image, KeepTogether,
                                NextPageTemplate, PageBreak, PageTemplate, Paragraph, Preformatted, Spacer, Table,
                                TableStyle)
from reportlab.lib.fonts import addMapping

OUT_TMP = "guide_tmp.pdf"
OUT = "Arcade_STM32_guide.pdf"

# --- polices (accents et symboles) ------------------------------------------------------
D = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("DV", D + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("DV-B", D + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("DV-I", D + "DejaVuSans-Oblique.ttf"))
pdfmetrics.registerFont(TTFont("DV-BI", D + "DejaVuSans-BoldOblique.ttf"))
pdfmetrics.registerFont(TTFont("DVM", D + "DejaVuSansMono.ttf"))
pdfmetrics.registerFont(TTFont("DVM-B", D + "DejaVuSansMono-Bold.ttf"))
for b, i, name in [(0, 0, "DV"), (1, 0, "DV-B"), (0, 1, "DV-I"), (1, 1, "DV-BI")]:
    addMapping("DV", b, i, name)
addMapping("DVM", 0, 0, "DVM")
addMapping("DVM", 1, 0, "DVM-B")
addMapping("DVM", 0, 1, "DVM")
addMapping("DVM", 1, 1, "DVM-B")

NAVY = colors.HexColor("#1F3B73")
INK = colors.HexColor("#222222")
MUTED = colors.HexColor("#5A6270")
HEAD_BG = colors.HexColor("#DDE6F5")
GRID = colors.HexColor("#B4BCCB")
CODE_BG = colors.HexColor("#F4F6FA")
NOTE_BG = colors.HexColor("#EEF6EA")
NOTE_BAR = colors.HexColor("#6AA84F")
WARN_BG = colors.HexColor("#FFF5E5")
WARN_BAR = colors.HexColor("#E69138")

# --- styles -----------------------------------------------------------------------------------
body = ParagraphStyle("body", fontName="DV", fontSize=10, leading=14.5, textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=8.5, leading=11.5, textColor=MUTED, spaceAfter=2)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=3, spaceAfter=8)
bullet = ParagraphStyle("bullet", parent=body, leftIndent=14, bulletIndent=3, spaceAfter=3)
h1 = ParagraphStyle("h1", fontName="DV-B", fontSize=16, leading=20, textColor=NAVY, spaceBefore=16, spaceAfter=8)
h2 = ParagraphStyle("h2", fontName="DV-B", fontSize=12, leading=16, textColor=NAVY, spaceBefore=10, spaceAfter=5)
title = ParagraphStyle("title", fontName="DV-B", fontSize=26, leading=32, textColor=NAVY, spaceAfter=6)
subtitle = ParagraphStyle("subtitle", fontName="DV", fontSize=13, leading=18, textColor=MUTED, spaceAfter=16)
cell = ParagraphStyle("cell", parent=body, fontSize=8.8, leading=11.8, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="DV-B")
code = ParagraphStyle("code", fontName="DVM", fontSize=8.2, leading=10.6, textColor=INK)
toc = ParagraphStyle("toc", parent=body, fontSize=10.5, leading=17, leftIndent=6, spaceAfter=0)

W = A4[0] - 4 * cm  # largeur utile (portrait)


def P(text, style=body):
    return Paragraph(text, style)


def bullets(items, style=bullet):
    return [Paragraph(t, style, bulletText="•") for t in items]


def table(rows, widths, header=True, font=cell):
    data = [[c if isinstance(c, Flowable) else Paragraph(c, cellb if (header and r == 0) else font)
             for c in row] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("GRID", (0, 0), (-1, -1), 0.5, GRID), ("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5),
          ("TOPPADDING", (0, 0), (-1, -1), 3.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 4)]
    if header:
        st.append(("BACKGROUND", (0, 0), (-1, 0), HEAD_BG))
    for r in range(1 if header else 0, len(rows)):
        if r % 2 == 0:
            st.append(("BACKGROUND", (0, r), (-1, r), colors.HexColor("#FAFBFD")))
    t.setStyle(TableStyle(st))
    return t


def box(title_text, items, bg=NOTE_BG, bar=NOTE_BAR):
    content = [Paragraph(f"<b>{title_text}</b>", ParagraphStyle("bt", parent=body, spaceAfter=3))]
    for it in items:
        content.append(Paragraph(it, ParagraphStyle("bi", parent=body, spaceAfter=2), bulletText="•"))
    t = Table([[content]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), bg), ("LINEBEFORE", (0, 0), (0, -1), 4, bar),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return KeepTogether([Spacer(1, 4), t, Spacer(1, 8)])


def codeblock(text):
    pre = Preformatted(text, code)
    t = Table([[pre]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), CODE_BG), ("BOX", (0, 0), (-1, -1), 0.5, GRID),
                           ("LEFTPADDING", (0, 0), (-1, -1), 8), ("TOPPADDING", (0, 0), (-1, -1), 6),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 6)]))
    return KeepTogether([t, Spacer(1, 8)])


def img(path, width):
    w, h = PILImage.open(path).size
    return Image(path, width=width, height=width * h / w)


def figure(path, width, cap):
    return KeepTogether([img(path, width), P(cap, caption)])


class Marker(Flowable):
    """Enregistre le numéro de la page où il est posé (pour y coller le diagramme vectoriel)."""
    pages = {}

    def __init__(self, key):
        super().__init__()
        self.key = key
        self.width = self.height = 0

    def draw(self):
        Marker.pages[self.key] = self.canv.getPageNumber()


# --- gabarits de page -------------------------------------------------------------------------
def decorate(canvas, doc):
    canvas.saveState()
    pw, ph = canvas._pagesize
    canvas.setStrokeColor(GRID)
    canvas.setLineWidth(0.5)
    canvas.line(2 * cm, 1.5 * cm, pw - 2 * cm, 1.5 * cm)
    canvas.setFont("DV", 8)
    canvas.setFillColor(MUTED)
    canvas.drawString(2 * cm, 1.05 * cm, "Arcade sur STM32H747I-DISCO — comprendre le projet")
    canvas.drawRightString(pw - 2 * cm, 1.05 * cm, f"page {doc.page}")
    canvas.restoreState()


def build():
    doc = BaseDocTemplate(OUT_TMP, pagesize=A4, title="Arcade sur STM32H747I-DISCO — comprendre le projet",
                          author="Gauthier", subject="Portage C++ de Pong, Space Invaders et Pacman")
    fp = Frame(2 * cm, 2 * cm, A4[0] - 4 * cm, A4[1] - 4 * cm, id="p")
    LW, LH = landscape(A4)
    fl = Frame(1.5 * cm, 2 * cm, LW - 3 * cm, LH - 3.5 * cm, id="l")
    doc.addPageTemplates([PageTemplate("portrait", [fp], onPage=decorate, pagesize=A4),
                          PageTemplate("landscape", [fl], onPage=decorate, pagesize=landscape(A4))])
    s = []

    # ===================================================================== couverture
    s += [Spacer(1, 0.6 * cm), P("Arcade sur STM32H747I-DISCO", title),
          P("Comprendre le projet : Pong, Space Invaders et Pacman, du Java au C++ embarqué", subtitle)]
    s.append(P("Ce document explique comment est construit le projet <b>Arcade_STM32</b> : le rôle de chaque partie "
               "du code, la façon dont les classes s'articulent et ce qui a changé par rapport à la version Java "
               "(<i>Arcade 3</i>). Chaque section peut se lire seule."))
    s.append(box("En bref", [
        "Trois jeux (Pong, Space Invaders, Pacman) dans un seul programme, choisis depuis un menu.",
        "La même architecture que le projet Java : <b>modèle-vue-contrôleur</b>, patron <b>Observateur</b>, "
        "patron <b>Fabrique</b> et classes communes aux trois jeux.",
        "Adapté à la carte : pas de threads, pas d'allocation dynamique (<i>new</i>), écran en double tampon.",
        "59 Ko de mémoire Flash, environ 4 Ko de RAM, 31 tests automatiques qui tournent sur PC.",
    ]))
    shots = [("capture_menu.png", "Le menu"), ("capture_pong.png", "Pong"),
             ("capture_space_invaders.png", "Space Invaders"), ("capture_pacman.png", "Pacman")]
    cw = W / 4
    cells = [[[img(p, cw - 0.25 * cm), P(c, caption)] for p, c in shots]]
    t = Table(cells, colWidths=[cw] * 4)
    t.setStyle(TableStyle([("ALIGN", (0, 0), (-1, -1), "CENTER"), ("VALIGN", (0, 0), (-1, -1), "TOP"),
                           ("LEFTPADDING", (0, 0), (-1, -1), 2), ("RIGHTPADDING", (0, 0), (-1, -1), 2)]))
    s += [t, P("Captures produites par la simulation sur PC : c'est exactement le même code de dessin que sur la carte.",
               caption)]

    s.append(P("Sommaire", h2))
    lines = ["1. Utiliser la carte", "2. Vue d'ensemble", "3. Les classes et leurs rôles",
             "4. Comment le programme tourne sans threads", "5. Le déroulement d'une partie",
             "6. Du Java au C++ : ce qui change", "7. L'affichage", "8. Organisation des fichiers",
             "9. Ajouter un quatrième jeu", "10. Compiler et tester",
             "Annexe A. Diagramme de classes complet", "Annexe B. Petit glossaire"]
    tt = Table([[P(lines[i], toc), P(lines[i + 6], toc)] for i in range(6)], colWidths=[W / 2, W / 2])
    tt.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 0), ("TOPPADDING", (0, 0), (-1, -1), 0),
                            ("BOTTOMPADDING", (0, 0), (-1, -1), 0)]))
    s += [tt, PageBreak()]

    # ===================================================================== 1. utiliser
    s.append(P("1. Utiliser la carte", h1))
    s.append(P("Flasher le programme", h2))
    s += bullets([
        "Branche la carte sur le port micro-USB <b>CN2</b> (marqué ST-LINK).",
        "Ouvre <b>STM32CubeProgrammer</b>, choisis ST-LINK et clique sur <b>Connect</b>.",
        "Dans l'onglet <b>Erasing &amp; Programming</b>, choisis <font face='DVM'>Binaries/Arcade.hex</font>, "
        "puis <b>Start Programming</b>.",
        "Clique sur <b>Disconnect</b> et appuie sur le bouton <b>RESET</b> : le menu s'affiche.",
    ])
    s.append(P("Le fichier <font face='DVM'>.hex</font> contient deux programmes : le jeu pour le cœur <b>Cortex-M7</b>, "
               "et un petit programme qui met le second cœur (<b>Cortex-M4</b>) en veille, car il ne sert pas ici."))
    s.append(P("Les commandes", h2))
    s.append(table([
        ["Dans la version Java (fenêtre Swing)", "Sur la carte"],
        ["Liste déroulante + bouton Play", "Menu : joystick haut/bas pour choisir, puis <b>SEL</b> ou <b>WAKEUP</b>"],
        ["Flèches ou ZQSD", "Joystick"],
        ["ESPACE : tirer (Space Invaders)", "<b>WAKEUP</b> (maintenu = tir répété, 300 ms minimum entre deux tirs)"],
        ["P : pause", "Appui <b>court</b> sur SEL (appui au centre du joystick)"],
        ["Entrée : rejouer en fin de partie", "SEL ou WAKEUP"],
        ["Changer de jeu dans la liste", "Appui <b>long</b> (1,5 s) sur SEL : retour au menu"],
    ], [W * 0.42, W * 0.58]))
    s.append(Spacer(1, 6))
    s.append(box("Si la carte redémarre toute seule ou si l'écran clignote", [
        "L'écran, la mémoire SDRAM et le processeur à 400 MHz peuvent consommer plus que les 300 mA qu'un port USB "
        "de PC accorde au ST-LINK.",
        "Alimente alors la carte par la prise <b>CN14</b> (5 V externe) avec le cavalier <b>JP6</b> sur <b>U5V</b>, "
        "avant de brancher le PC sur CN2.",
    ], bg=WARN_BG, bar=WARN_BAR))

    # ===================================================================== 2. vue d'ensemble
    s.append(CondPageBreak(9 * cm))
    s.append(P("2. Vue d'ensemble", h1))
    s.append(P("Le programme suit le modèle <b>MVC</b> (modèle-vue-contrôleur), exactement comme la version Java. "
               "Chaque bloc a un seul rôle :"))
    s.append(figure("overview.png", W, "Figure 1. Qui parle à qui : le joystick agit sur le jeu, le jeu prévient la vue, "
                                       "la vue dessine."))
    s.append(table([
        ["Bloc", "Rôle", "Équivalent Java"],
        ["<b>Game</b> (le modèle)", "Contient l'état de la partie et les règles. Ne sait rien de l'écran.",
         "Game, Pong, Spaceinvaders, PacmanGame"],
        ["<b>View</b> (la vue)", "Dessine le menu ou la partie. Elle est prévenue de chaque changement par le modèle "
                                 "(patron Observateur).", "View (JFrame, JLabel)"],
        ["<b>Controller</b>", "Lit le joystick et les boutons, puis appelle les méthodes du jeu. Crée les parties "
                              "grâce à la fabrique.", "Controller (KeyListener)"],
        ["<b>GameFactory</b>", "Construit le jeu demandé à partir de son type (patron Fabrique).", "GameFactory"],
        ["<b>Arcade</b>", "La boucle principale : fait tourner tout le reste.", "Main"],
        ["<b>platform</b>", "La seule partie qui touche au matériel : écran, joystick, horloge. "
                            "Une version « PC » existe pour les tests.", "Swing / la JVM"],
    ], [W * 0.2, W * 0.53, W * 0.27]))
    s.append(box("À retenir", [
        "Les jeux ne connaissent ni l'écran ni le joystick : ils ne voient que des appels comme "
        "<font face='DVM'>moveLeft()</font> ou <font face='DVM'>action()</font>.",
        "Pour faire tourner le même code sur PC, il suffit de remplacer <b>platform</b> : c'est ainsi que fonctionnent "
        "les tests.",
    ]))

    # ===================================================================== 3. classes
    s.append(CondPageBreak(12 * cm))
    s.append(P("3. Les classes et leurs rôles", h1))
    s.append(P("3.1 L'héritage : ce qui est commun aux trois jeux", h2))
    s.append(P("Les classes en bleu sont communes aux trois jeux ; chaque couleur correspond ensuite à un jeu "
               "(orange : Pong, rose : Space Invaders, violet : Pacman). En italique : les classes abstraites."))
    s.append(figure("hierarchy.png", W * 0.92, "Figure 2. Hiérarchie des classes (une flèche à pointe vide = « hérite de »)."))
    s.append(CondPageBreak(5 * cm))
    s.append(table([
        ["Classe commune", "Ce qu'elle apporte", "Qui l'utilise"],
        ["<b>Observable</b> / <b>Observer</b>", "Le patron Observateur : un objet observable prévient ses "
                                                "observateurs quand il change.", "Tout le modèle ; View est l'observateur"],
        ["<b>Entity</b>", "Une chose dessinable : position, image, vivante ou non, déplacement, collisions.",
         "Balle, envahisseurs, missiles..."],
        ["<b>Sprite</b>", "Une entité qui se déplace à l'horizontale (10 px par commande) sans sortir de l'écran.",
         "Raquette (Pong), vaisseau (Space Invaders)"],
        ["<b><i>GridEntity</i></b>", "Une entité qui avance case par case et ne tourne que lorsqu'elle est sur une case.",
         "Pacman, fantômes"],
        ["<b><i>Game</i></b>", "Tout ce qui fait une partie : état, score, vies, pause, boucle de jeu, "
                               "abonnement de la vue.", "Pong, Spaceinvaders, PacmanGame"],
        ["<b><i>Enemies&lt;T, N&gt;</i></b>", "Un groupe d'ennemis qui bouge tout seul à intervalle régulier "
                                              "(classe générique : T = type d'ennemi, N = nombre maximum).",
         "Invaders (10 envahisseurs), Ghosts (4 fantômes)"],
    ], [W * 0.22, W * 0.5, W * 0.28]))
    s.append(Spacer(1, 6))
    s.append(P("3.2 Ce que contient chaque jeu", h2))
    s.append(figure("contents.png", W, "Figure 3. Composition (losange plein = « contient »)."))
    s.append(CondPageBreak(9 * cm))
    s.append(P("3.3 Exemple : les règles de Pong", h2))
    s.append(P("Un jeu ne contient que ses règles. Voici toute la logique de Pong, dans la méthode "
               "<font face='DVM'>tick()</font> appelée toutes les 10 ms. La pause, les vies, l'écran « READY », "
               "l'affichage et le score sont hérités de <font face='DVM'>Game</font>."))
    s.append(codeblock(
        "void Pong::tick() {\n"
        "    if (ball_.getX() + ball_.sizeX() >= SIZE) speedX_ = -SPEED;   // bord droit\n"
        "    if (ball_.getX() <= 0) speedX_ = SPEED;                        // bord gauche\n"
        "    if (ball_.getY() <= 0) speedY_ = SPEED;                        // haut\n"
        "\n"
        "    // la balle touche la raquette en descendant : rebond\n"
        "    if (speedY_ > 0 && ball_.collides(paddle_)) {\n"
        "        speedY_ = -SPEED;\n"
        "        addScore(1);                                   // hérité de Game\n"
        "        if (score_ >= REBOUNDS_TO_WIN) { win(); return; }  // hérité de Game\n"
        "    }\n"
        "    ball_.move(speedX_, speedY_);                      // Entity prévient la vue\n"
        "\n"
        "    if (ball_.getY() > paddle_.getY()) loseLife();    // balle ratée : hérité de Game\n"
        "}"))

    # ===================================================================== 4. boucle
    s.append(CondPageBreak(16 * cm))
    s.append(P("4. Comment le programme tourne sans threads", h1))
    s.append(P("En Java, chaque jeu lance plusieurs <b>threads</b> : la boucle de jeu, le bloc d'envahisseurs, "
               "et même un thread par missile. Chacun fait <font face='DVM'>sleep()</font> puis agit."))
    s.append(P("La carte n'a pas de système d'exploitation pour gérer des threads. Le programme fait donc tourner "
               "<b>une seule boucle sans fin</b> qui regarde l'horloge (<font face='DVM'>HAL_GetTick()</font>, "
               "en millisecondes) et lance chaque tâche quand son heure est venue. On appelle cela un "
               "<b>ordonnancement coopératif</b> : chaque tâche fait un petit travail et rend la main tout de suite."))
    loop_tbl = table([
        ["Tâche", "Java", "Carte"],
        ["Lecture des commandes", "KeyListener (événements)", "toutes les 33 ms"],
        ["Règles de Pong", "thread, 10 ms", "tick() toutes les 10 ms"],
        ["Règles de Space Invaders", "thread, 15 ms", "tick() toutes les 15 ms"],
        ["Bloc d'envahisseurs", "thread, 20 + 8 × (nombre restant) ms, 25 ms au minimum", "pareil"],
        ["Missiles", "un thread par missile, 10 ms", "un seul pas commun toutes les 10 ms"],
        ["Pacman", "thread, 30 ms", "36 ms (*)"],
        ["Fantômes", "thread, 40 ms", "48 ms (*)"],
        ["Affichage", "repaint() de Swing", "toutes les 16 ms au plus, seulement si l'image a changé"],
    ], [2.8 * cm, 3.15 * cm, 3.35 * cm])
    loop_side = Table([[img("loop.png", 7.4 * cm), [loop_tbl, Spacer(1, 4), P(
        "(*) Les cases de Pacman passent de 24 à 20 px pour que le labyrinthe tienne dans l'écran ; "
        "les périodes sont allongées pour garder la même vitesse en cases par seconde.", small)]]],
        colWidths=[7.7 * cm, W - 7.7 * cm])
    loop_side.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (-1, -1), 0)]))
    s.append(loop_side)
    s.append(P("Figure 4. La boucle principale (Arcade::step) et la cadence de chaque tâche.", caption))
    s.append(codeblock(
        "void Arcade::step(uint32_t nowMs) {                       // appelée en boucle, sans fin\n"
        "    if (nowMs >= nextInputMs_) { ...; controller_.poll(nowMs); }   // ex-KeyListener\n"
        "    if (Game* g = controller_.game()) g->step(nowMs);             // ex-threads du jeu\n"
        "    if (nowMs >= nextFrameMs_ && view_.needsRedraw()) { ... view_.render(canvas); ... }\n"
        "}"))
    s.append(box("À retenir", [
        "Une tâche ne doit jamais attendre (pas de <font face='DVM'>sleep()</font>, pas de boucle d'attente) : "
        "sinon tout le jeu se fige.",
        "Plus besoin de <font face='DVM'>synchronized</font> : les tâches s'exécutent l'une après l'autre, "
        "jamais en même temps.",
    ]))

    # ===================================================================== 5. partie
    s.append(CondPageBreak(14 * cm))
    s.append(P("5. Le déroulement d'une partie", h1))
    s.append(P("Une partie passe par cinq états (<font face='DVM'>GameState</font>), communs aux trois jeux et "
               "gérés par la classe <font face='DVM'>Game</font>. La vue affiche un message pour chacun : "
               "« READY ! », « PAUSE », « GAME OVER » ou « YOU WIN ! »."))
    s.append(figure("states.png", W * 0.78, "Figure 5. Les états d'une partie et ce qui fait passer de l'un à l'autre."))
    s.append(P("Lancer une partie : le rôle de la fabrique", h2))
    s.append(P("Quand tu choisis un jeu dans le menu, le contrôleur ne sait pas construire un Pong ou un Pacman : "
               "il demande à la <b>fabrique</b> un jeu du type choisi et ne manipule ensuite qu'un "
               "<font face='DVM'>Game</font>. C'est ce qui permet d'ajouter un jeu sans toucher au contrôleur."))
    s.append(codeblock(
        "void Controller::newGame(TypeGame type, uint32_t nowMs) {\n"
        "    stopCurrent();                         // arrête et détruit la partie précédente\n"
        "    game_ = &factory_.createGame(type);    // la fabrique construit le bon jeu\n"
        "    view_.setGame(*game_);                 // la vue passe du menu au jeu\n"
        "    game_->attach(&view_);                 // la vue observe le jeu et ses entités\n"
        "    game_->refresh();                      // premier affichage\n"
        "    game_->start(nowMs);                   // démarre l'état READY\n"
        "}"))

    # ===================================================================== 6. Java -> C++
    s.append(CondPageBreak(10 * cm))
    s.append(P("6. Du Java au C++ : ce qui change", h1))
    s.append(P("L'architecture est la même ; ce sont les outils que Java fournit « gratuitement » qui doivent être "
               "remplacés sur un microcontrôleur."))
    s.append(table([
        ["Java", "C++ sur la carte", "Pourquoi"],
        ["Threads, sleep()", "Une boucle principale et des tâches périodiques (section 4)", "Pas de système d'exploitation"],
        ["synchronized, volatile", "Supprimés", "Un seul fil d'exécution"],
        ["new Pong(), new Bullet()", "Objets construits dans des zones réservées à l'avance (placement new)",
         "Pas de tas : la mémoire est connue à la compilation"],
        ["ArrayList, CopyOnWriteArrayList", "FixedList&lt;T, N&gt; (liste de taille fixe) et Pool&lt;T, N&gt; "
                                            "(réserve de missiles)", "Idem"],
        ["instanceof dans la vue", "Chaque objet observable indique sa nature : kind()",
         "Pas d'informations de type à l'exécution (RTTI) en embarqué"],
        ["ImageIcon (fichiers PNG)", "Images converties une fois pour toutes en tableaux de pixels, stockés en Flash",
         "Pas de système de fichiers"],
        ["Math.random()", "Random (générateur xorshift), mélangé avec l'instant des appuis",
         "Léger et sans dépendance"],
        ["JFrame, JLabel, repaint()", "View + Canvas dessinent dans la mémoire de l'écran (section 7)", "Pas de Swing"],
    ], [W * 0.25, W * 0.45, W * 0.30]))
    s.append(Spacer(1, 6))
    s.append(P("Zoom : pourquoi éviter l'allocation dynamique ?", h2))
    s += bullets([
        "Sur la carte, la RAM rapide ne fait que 128 Ko. Avec <font face='DVM'>new</font> et "
        "<font face='DVM'>delete</font> répétés, la mémoire se fragmente et une allocation peut échouer au bout de "
        "plusieurs minutes de jeu.",
        "Ici, toute la mémoire est réservée au démarrage : si le programme démarre, il ne manquera jamais de mémoire.",
        "La fabrique possède <b>un seul emplacement</b>, assez grand pour le plus gros des trois jeux ; elle y "
        "construit le jeu demandé après avoir détruit le précédent.",
    ])

    # ===================================================================== 7. affichage
    s.append(CondPageBreak(12 * cm))
    s.append(P("7. L'affichage", h1))
    s.append(P("L'écran de 800 x 480 pixels lit en permanence une image rangée dans la mémoire externe (SDRAM). "
               "Si l'on dessinait directement dans cette image, on verrait les objets s'effacer et se redessiner : "
               "l'écran clignoterait. Le programme utilise donc <b>deux images</b> (deux « tampons »)."))
    s.append(figure("buffers.png", W, "Figure 6. Le double tampon : on dessine dans l'image cachée pendant que l'autre "
                                      "est affichée, puis on les échange."))
    s += bullets([
        "<b>View::render()</b> efface l'image cachée, dessine le décor du jeu, les entités, le score, les vies et le "
        "message d'état.",
        "L'effacement (384 000 pixels) est confié au <b>DMA2D</b>, un circuit de la puce qui remplit la mémoire bien "
        "plus vite que le processeur.",
        "L'échange des deux images est demandé au contrôleur d'écran (<b>LTDC</b>) pour le prochain <b>retour de "
        "balayage</b>, le court instant où l'écran a fini une image et n'a pas commencé la suivante : aucune "
        "déchirure n'est visible.",
        "Le processeur a une mémoire cache : avant chaque échange, on s'assure que les pixels dessinés sont bien "
        "écrits en SDRAM, sinon l'écran afficherait une image incomplète.",
        "Rien n'est redessiné si rien n'a bougé : la vue sait qu'elle doit redessiner parce que le modèle l'a "
        "prévenue (patron Observateur).",
    ])
    s.append(P("Les entrées", h2))
    s.append(P("Le joystick à 4 directions, son appui central (SEL) et le bouton WAKEUP sont lus par le BSP "
               "(les pilotes de la carte fournis par ST) dans <font face='DVM'>platform::inputRead()</font>, "
               "toutes les 33 ms. Le contrôleur repère les appuis (passage de relâché à appuyé) et mesure leur "
               "durée pour distinguer un appui court d'un appui long sur SEL."))

    # ===================================================================== 8. fichiers
    s.append(CondPageBreak(6 * cm))
    s.append(P("8. Organisation des fichiers", h1))
    s.append(codeblock(
        "Arcade_STM32/\n"
        "├── Game/          le programme, en C++, indépendant du matériel\n"
        "│   ├── Inc/       les en-têtes (.hpp) : une classe par fichier\n"
        "│   └── Src/       le code (.cpp)\n"
        "├── Platform/\n"
        "│   ├── STM32H747I-DISCO/   écran, joystick, horloge sur la carte (BSP de ST)\n"
        "│   └── Host/               les mêmes fonctions simulées sur PC (tests)\n"
        "├── Firmware/      tout ce qu'il faut pour compiler pour la carte : main.c,\n"
        "│                  démarrage, configuration, build.mk, get_st_drivers.sh\n"
        "├── Binaries/      Arcade.hex : le programme prêt à flasher\n"
        "├── Tests/         tests automatiques sur PC (sim_main.cpp)\n"
        "├── Tools/         scripts Python : images PNG -> C++, police, diagramme de classes\n"
        "└── Docs/          captures d'écran, diagramme de classes (.png, .svg, .puml)"))
    s.append(table([
        ["Fichiers", "Contenu"],
        ["Observer.hpp, Entity.hpp, Game.hpp, Enemies.hpp, GridEntity.hpp", "Les classes communes"],
        ["Pong.*, Spaceinvaders.*, Invaders.*, Bullet.hpp, PacmanGame.*, Maze.*", "Les trois jeux"],
        ["View.*, Controller.*, GameFactory.*, TypeGame.hpp, Arcade.*, Main.cpp", "MVC, fabrique, boucle principale"],
        ["Containers.hpp, Random.*, Config.hpp", "Outils : listes, réserve d'objets, hasard, réglages"],
        ["Canvas.*, Font.*, Images.*", "Dessin, police de caractères, images converties"],
    ], [W * 0.62, W * 0.38]))

    # ===================================================================== 9. 4e jeu
    s.append(P("9. Ajouter un quatrième jeu", h1))
    s.append(P("Grâce aux classes communes, un nouveau jeu (par exemple un casse-briques) ne demande que ses règles :"))
    for i, t_ in enumerate([
        "Créer <font face='DVM'>Breakout.hpp/.cpp</font> : une classe qui hérite de <font face='DVM'>Game</font> "
        "et redéfinit <font face='DVM'>tick()</font>, <font face='DVM'>moveLeft()</font>, "
        "<font face='DVM'>moveRight()</font> (et <font face='DVM'>paintBackground()</font> si besoin).",
        "Réutiliser <font face='DVM'>Sprite</font> pour la raquette et <font face='DVM'>Entity</font> pour la balle "
        "et les briques, et les déclarer à la vue avec <font face='DVM'>track()</font>.",
        "Ajouter <font face='DVM'>Breakout</font> dans <font face='DVM'>TypeGame</font> "
        "(nom et aide affichés dans le menu).",
        "Ajouter un cas dans <font face='DVM'>GameFactory::createGame()</font> et "
        "<font face='DVM'>release()</font>, et le prendre en compte dans la taille de l'emplacement.",
        "Convertir ses images avec <font face='DVM'>Tools/make_images.py</font>.",
    ], 1):
        s.append(Paragraph(t_, bullet, bulletText=f"{i}."))
    s.append(P("Le contrôleur, la vue, la boucle principale et la plateforme ne changent pas : c'est tout l'intérêt "
               "de l'approche objet."))

    # ===================================================================== 10. compiler
    s.append(CondPageBreak(5.5 * cm))
    s.append(P("10. Compiler et tester", h1))
    s.append(codeblock(
        "# Programme pour la carte (outils : arm-none-eabi-gcc, make, git)\n"
        "cd Firmware\n"
        "bash get_st_drivers.sh      # une seule fois : pilotes HAL, CMSIS et BSP de ST\n"
        "make -f build.mk            # -> build/Arcade.hex\n"
        "\n"
        "# Tests sur PC (menu + 3 jeux, 31 vérifications, captures dans Tests/out/)\n"
        "make -C Tests -f tests.mk run\n"
        "\n"
        "# Diagramme de classes\n"
        "python3 Tools/class_diagram.py Docs"))
    s.append(P("Les tests font jouer les trois jeux en pilote automatique sur PC et vérifient le menu, les états, "
               "le score, les vies, les collisions et la cohérence entre le modèle et la vue. Le programme pour la "
               "carte compile sans avertissement, mais il n'a pas encore été essayé sur une vraie carte."))

    # ===================================================================== annexe A (paysage)
    s += [NextPageTemplate("landscape"), PageBreak(),
          P("Annexe A. Diagramme de classes complet", h1),
          P("Diagramme vectoriel : zoome dans le PDF pour lire les attributs et les méthodes. Le fichier "
            "<font face='DVM'>Docs/diagramme_classes.svg</font> (ou <font face='DVM'>.png</font>) contient la même "
            "chose ; <font face='DVM'>.puml</font> en est la source PlantUML.", small),
          Marker("classes"), NextPageTemplate("portrait"), PageBreak()]

    # ===================================================================== annexe B
    s.append(P("Annexe B. Petit glossaire", h1))
    s.append(table([
        ["Terme", "Signification"],
        ["BSP", "Board Support Package : pilotes fournis par ST pour les composants de la carte (écran, joystick, "
                "SDRAM...)."],
        ["HAL", "Hardware Abstraction Layer : bibliothèque de ST pour piloter les périphériques du microcontrôleur."],
        ["Cortex-M7 / M4", "Les deux cœurs du STM32H747. Le jeu tourne sur le M7 (400 MHz) ; le M4 est mis en veille."],
        ["SDRAM", "Mémoire externe de 32 Mo où sont rangées les deux images de l'écran."],
        ["LTDC / DSI", "Contrôleur d'écran du STM32 et liaison série rapide vers l'écran : ils envoient l'image en "
                       "continu à l'afficheur."],
        ["DMA2D", "Accélérateur graphique de la puce : remplit ou copie des zones d'image sans le processeur."],
        ["Double tampon", "Deux images : l'une est affichée pendant qu'on dessine l'autre, puis on les échange."],
        ["Retour de balayage", "Court instant entre deux images de l'écran, idéal pour changer d'image sans déchirure."],
        ["Mémoire cache", "Petite mémoire rapide du processeur ; il faut la vider avant que l'écran lise les pixels."],
        ["Ordonnancement coopératif", "Une boucle unique qui lance chaque tâche à son tour ; chaque tâche rend vite "
                                      "la main."],
        ["placement new", "Construire un objet C++ dans une zone mémoire déjà réservée, sans allocation dynamique."],
        ["RTTI", "Run-Time Type Information : ce qui permet instanceof / dynamic_cast ; souvent désactivé en "
                 "embarqué."],
        ["Patron Observateur", "Un objet (observable) prévient automatiquement ceux qui l'observent quand il change."],
        ["Patron Fabrique", "Un objet chargé de construire d'autres objets à partir d'un type, pour que le reste du "
                            "code n'ait pas à les connaître."],
        ["ST-LINK", "Programmateur et débogueur intégré à la carte (port CN2)."],
    ], [W * 0.27, W * 0.73]))

    doc.build(s)


def merge_class_diagram():
    reader = PdfReader(OUT_TMP)
    writer = PdfWriter()
    writer.append(reader)
    page = writer.pages[Marker.pages["classes"] - 1]
    diag = PdfReader("classes.pdf").pages[0]
    dw, dh = float(diag.mediabox.width), float(diag.mediabox.height)
    pw, ph = float(page.mediabox.width), float(page.mediabox.height)
    left, right, bottom, top = 1.5 * cm, 1.5 * cm, 2.0 * cm, 3.6 * cm  # place laissée au titre
    aw, ah = pw - left - right, ph - bottom - top
    f = min(aw / dw, ah / dh)
    tx = left + (aw - dw * f) / 2
    ty = bottom + (ah - dh * f) / 2
    page.merge_transformed_page(diag, Transformation().scale(f, f).translate(tx, ty))
    writer.add_metadata({"/Title": "Arcade sur STM32H747I-DISCO — comprendre le projet", "/Author": "Gauthier"})
    with open(OUT, "wb") as fh:
        writer.write(fh)


if __name__ == "__main__":
    build()
    merge_class_diagram()
    print("OK", Marker.pages)
