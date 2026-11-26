#!/usr/bin/env python3
"""
Diagramme de classes UML du projet Arcade (portage C++ pour STM32H747I-DISCO, version FreeRTOS).

Produit, à partir d'une seule description :
  - Docs/diagramme_classes.puml  (source PlantUML, modifiable / affichable dans IntelliJ, VS Code, plantuml.com)
  - Docs/diagramme_classes.dot   (source Graphviz), rendu en .svg et .png si "dot" est installé

Usage : python3 class_diagram.py <dossier_sortie>
"""
import html
import os
import shutil
import subprocess
import sys

# --------------------------------------------------------------------------------------------
# Modèle : paquetage -> classes (nom, stéréotype, attributs, méthodes).
# Visibilité : + public, # protégé, - privé ; "~" en tête = méthode abstraite (virtuelle pure).
# --------------------------------------------------------------------------------------------
PACKAGES = [
    ("Commun aux 3 jeux", "#EEF3FB", [
        ("Observer", "interface", [], ["~+ update(objet : Observable&)"]),
        ("Observable", "abstract", ["- observers_ : Observer*[2]", "- kind_ : Kind"],
         ["+ add(o : Observer*)", "+ remove(o : Observer*)", "+ notifyObserver()", "+ kind() : Kind"]),
        ("Entity", "", ["# x_, y_ : int", "# image_ : const Image*", "# alive_ : bool"],
         ["+ getX(), getY(), sizeX(), sizeY()", "+ isAlive() : bool", "+ kill()", "+ move(dx, dy) {virtual}",
          "+ collides(e : Entity&, margin) : bool"]),
        ("Sprite", "", ["+ STEP = 10", "- maxPositionX_ : int"], ["+ moveLeft()", "+ moveRight()"]),
        ("GridEntity", "abstract", ["# startX_, startY_ : int", "# dx_, dy_ : int"],
         ["~+ step(maze : Maze&)", "+ reset() {virtual}", "# aligned() : bool", "# col(), row() : int"]),
        ("Game", "abstract", ["# state_ : GameState", "# score_, lives_ : int", "- width_, height_, period_ : int",
                              "- subjects_ : FixedList<Observable, 40>"],
         ["+ start(), stop() {virtual}", "- run() : boucle du jeu (tâche)", "+ moveLeft(), moveRight(), moveUp(), moveDown()", "+ action()",
          "+ togglePlayPause()", "+ getBackgroundColor() : uint32",
          "+ enemiesMoved()", "+ attach(o), detach(o), refresh()", "~# tick()", "# resetRound()",
          "# loseLife(), win(), addScore(n)", "# track(s), untrack(s)"]),
        ("Enemies<T, N>", "abstract", ["# game_ : Game&", "# sprites_ : FixedList<T, N>", "# alive_ : bool",
                                       "- speed_ : int"],
         ["+ start(), stop()", "+ getList() : FixedList<T, N>&", "+ reset() {virtual}",
          "# period() : int {virtual}", "~# move()", "# create(args...) : T*", "- run() : boucle (tâche)"]),
        ("Task", "abstract", ["- handle_ : TaskHandle_t", "- tcb_ : StaticTask_t", "- stack_ : StackType_t[768]"],
         ["+ startTask(nom, priorité)", "+ stopTask()", "~# run()", "# sleepUntil(réveil, ms) {static}"]),
        ("ModelLock", "", ["- mutex FreeRTOS (static)"], ["+ init(), take(), give() {static}"]),
        ("Synchronized", "", [], ["+ Synchronized() : take()", "+ ~Synchronized() : give()"]),
        ("GameState", "enumeration", ["Ready", "Play", "Pause", "Lost", "Win"], []),
        ("TypeGame", "enumeration", ["Pong", "SpaceInvaders", "Pacman"], []),
        ("GameFactory", "", ["- storage_ : octets[taille du plus gros jeu]", "- current_ : Game*"],
         ["+ createGame(type : TypeGame) : Game&", "+ release()"]),
        ("FixedList<T, N>", "", ["- items_ : T*[N]", "- size_ : int"],
         ["+ add(item), remove(item), contains(item)", "+ size() : int"]),
        ("Pool<T, N>", "", ["- storage_ : octets[N][sizeof(T)]", "- used_ : bool[N]"],
         ["+ create(args...) : T*", "+ destroy(obj : T*)"]),
        ("Random", "singleton", ["- state_ : uint32"], ["+ instance() : Random& {static}", "+ nextInt(n) : int",
                                                        "+ mix(entropy)"]),
    ]),
    ("Modèle-Vue-Contrôleur et tâches FreeRTOS", "#F3F8EC", [
        ("View", "", ["- table_ : FixedList<const Entity, 40>", "- current_ : const Game*", "- decor_ : const Maze*",
                      "- selected_ : int", "- dirty_ : bool"],
         ["+ update(objet : Observable&)", "+ showMenu(), setGame(g)", "+ selectNext(), selectPrevious()",
          "+ getTypeGame() : TypeGame", "+ needsPublish() : bool", "+ publish(out : Scene&)"]),
        ("Controller", "", ["- view_ : View&", "- factory_ : GameFactory", "- game_ : Game*", "- type_ : TypeGame"],
         ["+ poll(nowMs)", "+ showMenu()", "- newGame(type)", "- stopCurrent()"]),
        ("Arcade", "", ["- view_ : View", "- controller_ : Controller", "- input_ : InputTask",
                        "- render_ : RenderTask"], ["+ init() : bool", "+ start()"]),
        ("InputTask", "", ["- controller_ : Controller&"], ["- run() : toutes les 33 ms, poll()"]),
        ("RenderTask", "", ["- view_ : View&", "- renderer_ : Renderer", "- scene_ : Scene"],
         ["- run() : toutes les 16 ms, publish() puis render()"]),
    ]),
    ("Dessin", "#E8F6F3", [
        ("Renderer", "", [], ["+ render(s : const Scene&, c : Canvas&)",
                               "- renderMenu(s, c), renderGame(s, c)", "- paintMaze(s, c, x0, y0) {static}"]),
        ("Scene", "struct", ["+ menu, selected, state : uint8", "+ width, height : int16", "+ score, lives : int32",
                             "+ background : uint32", "+ spriteCount, hasMaze : uint8",
                             "+ sprites : SceneSprite[40]", "+ maze : char[21][19]"], []),
        ("SceneSprite", "struct", ["+ x, y : int16", "+ image : uint8"], []),
    ]),
    ("Pong", "#FFF4E6", [
        ("Pong", "", ["- ball_ : Entity", "- paddle_ : Sprite", "- speedX_, speedY_ : int"],
         ["+ moveLeft(), moveRight()", "# tick(), resetRound()"]),
    ]),
    ("Space Invaders", "#FBEFF2", [
        ("Spaceinvaders", "", ["- sprite_ : Sprite", "- enemies_ : Invaders", "- pool_ : Pool<Bullet, 16>",
                               "- bullets_ : FixedList<Bullet, 16>"],
         ["+ moveLeft(), moveRight(), action()", "+ start(), stop(), enemiesMoved()", "# tick(), resetRound()",
          "- launchBullet(x, y, speed)", "- collisions(), moveBullets()"]),
        ("BulletsTask", "", ["- game_ : Spaceinvaders&"], ["- run() : toutes les 10 ms, moveBullets()"]),
        ("Invaders", "", ["- step_ : int", "- maxPositionX_ : int"], ["# period() : int", "# move()"]),
        ("Bullet", "", ["- speed_ : int", "- maxPositionY_ : int"], ["+ getSpeed() : int", "+ move(dx, dy)"]),
    ]),
    ("Pacman", "#F0EEFA", [
        ("PacmanGame", "", ["- maze_ : Maze", "- pacman_ : Pacman", "- enemies_ : Ghosts"],
         ["+ moveLeft(), moveRight(), moveUp(), moveDown()", "+ enemiesMoved()",
          "+ start(), stop()", "# tick(), resetRound()", "- hitByGhost() : bool"]),
        ("Maze", "", ["+ TILE = 20, STEP = 4", "- grid_ : char[21][19]", "- pellets_ : int"],
         ["+ isWall(c, r), hasPellet(c, r)", "+ canEnter(c, r, dx, dy) : bool", "+ eat(c, r) : bool",
          "+ pelletsLeft() : int", "+ copyGrid(out)"]),
        ("Pacman", "", ["- wantX_, wantY_ : int"], ["+ moveLeft(), moveRight(), moveUp(), moveDown()",
                                                   "+ step(maze)", "+ reset()"]),
        ("Ghost", "", [], ["+ step(maze)", "- chooseDirection(maze)"]),
        ("Ghosts", "", ["- maze_ : const Maze&"], ["# move()", "+ reset()"]),
    ]),
    ("Plateforme (carte / PC)", "#F2F2F2", [
        ("Canvas", "", ["- pixels_ : uint32*"], ["+ clear(), fillRect(), fillCircle()", "+ drawImage(img, x, y)",
                                                  "+ drawText(font, x, y, texte)"]),
        ("Image", "struct", ["+ width, height : uint16", "+ pixels : const uint32*"], []),
        ("platform", "namespace", [], ["+ millis() : uint32", "+ inputRead() : InputState",
                                       "+ displayBeginFrame(), displayEndFrame()"]),
    ]),
]

# Relations : (source, cible, type, étiquette, multiplicité côté cible)
#   inherit : source hérite de cible          realize : source réalise l'interface cible
#   compose : source contient cible           aggregate : source référence une collection de cible
#   assoc   : source connaît cible            depend : source utilise cible
RELATIONS = [
    ("Entity", "Observable", "inherit", "", ""),
    ("Game", "Observable", "inherit", "", ""),
    ("Maze", "Observable", "inherit", "", ""),
    ("View", "Observer", "realize", "", ""),
    ("Observable", "Observer", "aggregate", "observers", "0..2"),
    ("Sprite", "Entity", "inherit", "", ""),
    ("GridEntity", "Entity", "inherit", "", ""),
    ("Bullet", "Entity", "inherit", "", ""),
    ("Pacman", "GridEntity", "inherit", "", ""),
    ("Ghost", "GridEntity", "inherit", "", ""),
    ("Pong", "Game", "inherit", "", ""),
    ("Spaceinvaders", "Game", "inherit", "", ""),
    ("PacmanGame", "Game", "inherit", "", ""),
    ("Invaders", "Enemies<T, N>", "inherit", "<T = Entity, N = 10>", ""),
    ("Ghosts", "Enemies<T, N>", "inherit", "<T = Ghost, N = 4>", ""),
    ("Enemies<T, N>", "Game", "assoc", "game_", "1"),
    ("Game", "GameState", "assoc", "state_", "1"),
    ("Game", "Observable", "aggregate", "subjects_", "*"),
    ("Pong", "Entity", "compose", "ball_", "1"),
    ("Pong", "Sprite", "compose", "paddle_", "1"),
    ("Spaceinvaders", "Sprite", "compose", "sprite_", "1"),
    ("Spaceinvaders", "Invaders", "compose", "enemies_", "1"),
    ("Spaceinvaders", "Bullet", "compose", "bullets_ (Pool)", "0..16"),
    ("Invaders", "Entity", "compose", "envahisseurs", "10"),
    ("PacmanGame", "Maze", "compose", "maze_", "1"),
    ("PacmanGame", "Pacman", "compose", "pacman_", "1"),
    ("PacmanGame", "Ghosts", "compose", "enemies_", "1"),
    ("Ghosts", "Ghost", "compose", "fantômes", "4"),
    ("Ghosts", "Maze", "assoc", "maze_", "1"),
    ("Arcade", "View", "compose", "view_", "1"),
    ("Arcade", "Controller", "compose", "controller_", "1"),
    ("Arcade", "InputTask", "compose", "input_", "1"),
    ("Arcade", "RenderTask", "compose", "render_", "1"),
    ("InputTask", "Task", "inherit", "", ""),
    ("RenderTask", "Task", "inherit", "", ""),
    ("BulletsTask", "Task", "inherit", "", ""),
    ("Game", "Task", "inherit", "«private»", ""),
    ("Enemies<T, N>", "Task", "inherit", "«private»", ""),
    ("Spaceinvaders", "BulletsTask", "compose", "bulletsTask_", "1"),
    ("InputTask", "Controller", "assoc", "controller_", "1"),
    ("RenderTask", "View", "assoc", "view_", "1"),
    ("RenderTask", "Renderer", "compose", "renderer_", "1"),
    ("RenderTask", "Scene", "compose", "scene_", "1"),
    ("Scene", "SceneSprite", "compose", "sprites", "0..40"),
    ("View", "Scene", "depend", "«remplit»", ""),
    ("Renderer", "Scene", "depend", "«dessine»", ""),
    ("Synchronized", "ModelLock", "depend", "", ""),
    ("Task", "Synchronized", "depend", "«utilise»", ""),
    ("View", "Maze", "assoc", "decor_", "0..1"),
    ("Controller", "View", "assoc", "view_", "1"),
    ("Controller", "GameFactory", "compose", "factory_", "1"),
    ("Controller", "Game", "assoc", "game_", "0..1"),
    ("GameFactory", "TypeGame", "depend", "", ""),
    ("GameFactory", "Pong", "depend", "«create»", ""),
    ("GameFactory", "Spaceinvaders", "depend", "«create»", ""),
    ("GameFactory", "PacmanGame", "depend", "«create»", ""),
    ("View", "Game", "assoc", "current_", "0..1"),
    ("View", "Entity", "aggregate", "table_", "*"),
    ("Renderer", "Canvas", "depend", "", ""),
    ("Entity", "Image", "assoc", "image_", "1"),
    ("Controller", "platform", "depend", "", ""),
    ("Arcade", "platform", "depend", "", ""),
    ("Spaceinvaders", "Pool<T, N>", "depend", "", ""),
    ("Game", "FixedList<T, N>", "depend", "", ""),
]


def ident(name):
    return "".join(ch if ch.isalnum() else "_" for ch in name)


# --------------------------------------------------------------------------------------------
# PlantUML
# --------------------------------------------------------------------------------------------
def emit_puml():
    out = ["@startuml", "' Diagramme de classes - Arcade (Pong, Space Invaders, Pacman) sur STM32H747I-DISCO, version FreeRTOS",
           "' Généré par Tools/class_diagram.py", "skinparam classAttributeIconSize 0",
           "skinparam packageStyle rectangle", "hide empty members", ""]
    alias = {}
    for pkg, color, classes in PACKAGES:
        out.append(f'package "{pkg}" {color} {{')
        for name, stereo, attrs, meths in classes:
            a = ident(name)
            alias[name] = a
            kind = {"interface": "interface", "abstract": "abstract class", "enumeration": "enum"}.get(stereo, "class")
            st = f" <<{stereo}>>" if stereo in ("singleton", "struct", "namespace") else ""
            out.append(f'  {kind} "{name}" as {a}{st} {{')
            for at in attrs:
                out.append(f"    {at}")
            for m in meths:
                out.append(f"    {{abstract}} {m[1:]}" if m.startswith("~") else f"    {m}")
            out.append("  }")
        out.append("}")
        out.append("")
    arrows = {"inherit": "<|--", "realize": "<|..", "compose": "*--", "aggregate": "o--",
              "assoc": "-->", "depend": "..>"}
    for src, dst, kind, label, mult in RELATIONS:
        s, d = alias[src], alias[dst]
        clean = label.replace("<", "").replace(">", "")  # "<" / ">" = sens de lecture en PlantUML
        lab = f" : {clean}" if clean else ""
        if kind in ("inherit", "realize"):
            out.append(f"{d} {arrows[kind]} {s}{lab}")
        else:
            m = f' "{mult}"' if mult else ""
            out.append(f"{s} {arrows[kind]}{m} {d}{lab}")
    out.append("@enduml")
    return "\n".join(out) + "\n"


# --------------------------------------------------------------------------------------------
# Graphviz (rendu SVG / PNG)
# --------------------------------------------------------------------------------------------
def member_html(text):
    abstract = text.startswith("~")  # "~" = méthode abstraite (virtuelle pure), suivie de sa visibilité
    t = html.escape(text[1:] if abstract else text)
    return f"<I>{t}</I>" if abstract else t


HEADER_COLORS = ["#C9D8F0", "#D5E8C4", "#BFE6DD", "#FFE0B8", "#F7CCD6", "#DCD5F5", "#E0E0E0"]


def class_label(name, stereo, attrs, meths, color):
    head = ""
    if stereo:
        head += f'<FONT POINT-SIZE="10">«{html.escape(stereo)}»</FONT><BR/>'
    title = html.escape(name)
    head += f"<I><B>{title}</B></I>" if stereo in ("abstract", "interface") else f"<B>{title}</B>"
    rows = [f'<TR><TD BGCOLOR="{color}">{head}</TD></TR>']
    if attrs or stereo not in ("interface", "namespace"):
        body = '<BR ALIGN="LEFT"/>'.join(member_html(a) for a in attrs) + ('<BR ALIGN="LEFT"/>' if attrs else " ")
        rows.append(f'<TR><TD ALIGN="LEFT" BALIGN="LEFT">{body}</TD></TR>')
    if meths:
        body = '<BR ALIGN="LEFT"/>'.join(member_html(m) for m in meths) + '<BR ALIGN="LEFT"/>'
        rows.append(f'<TR><TD ALIGN="LEFT" BALIGN="LEFT">{body}</TD></TR>')
    return ('<<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4" BGCOLOR="#FFFFFF">'
            + "".join(rows) + "</TABLE>>")


def legend():
    rows = ['<TR><TD COLSPAN="2" BGCOLOR="#EEEEEE"><B>Légende</B></TD></TR>']
    for i, (pkg, _, _) in enumerate(PACKAGES):
        rows.append(f'<TR><TD BGCOLOR="{HEADER_COLORS[i]}" WIDTH="30"> </TD><TD ALIGN="LEFT">{html.escape(pkg)}</TD></TR>')
    for sym, txt in [("──▷", "hérite de"), ("- - ▷", "réalise (interface)"), ("◆──>", "composition (contient)"),
                     ("◇──>", "agrégation (référence une collection)"), ("──>", "association"),
                     ("- - >", "dépendance / «create»"), ("<I>italique</I>", "classe ou méthode abstraite"),
                     ("+ # -", "public, protégé, privé")]:
        cell = sym if sym.startswith("<I>") else html.escape(sym)
        rows.append(f'<TR><TD>{cell}</TD><TD ALIGN="LEFT">{html.escape(txt)}</TD></TR>')
    return '<<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">' + "".join(rows) + "</TABLE>>"


def emit_dot():
    out = ['digraph Arcade {',
           '  graph [rankdir=TB, fontname="Helvetica", nodesep=0.3, ranksep=0.55, splines=spline,',
           '         label="Arcade (Pong, Space Invaders, Pacman) — version FreeRTOS pour STM32H747I-DISCO : diagramme de classes",',
           '         labelloc=t, fontsize=20];',
           '  node [shape=plaintext, fontname="Helvetica", fontsize=10];',
           '  edge [fontname="Helvetica", fontsize=9, color="#333333"];']
    for i, (pkg, _, classes) in enumerate(PACKAGES):
        for name, stereo, attrs, meths in classes:
            out.append(f"  {ident(name)} [label={class_label(name, stereo, attrs, meths, HEADER_COLORS[i])}];")
    out.append(f"  legend [label={legend()}];")
    # rangées imposées pour un rendu lisible
    out.append("  { rank=same; Observer; Observable; legend; }")
    out.append("  { rank=same; Pong; Spaceinvaders; PacmanGame; }")
    out.append("  { rank=same; GameState; TypeGame; GameFactory; FixedList_T__N_; Pool_T__N_; Random; }")
    out.append("  { rank=same; Canvas; Image; platform; }")
    out.append("  Arcade -> GameState [style=invis];")
    out.append("  GameState -> Canvas [style=invis];")
    for src, dst, kind, label, mult in RELATIONS:
        s, d = ident(src), ident(dst)
        lab = html.escape(label)
        extra = f', label="{lab}"' if lab else ""
        if kind in ("inherit", "realize"):
            style = ", style=dashed" if kind == "realize" else ""
            out.append(f"  {d} -> {s} [dir=back, arrowtail=onormal, arrowsize=1.3{style}{extra}];")
            continue
        extra += f', headlabel="{mult}"' if mult else ""
        if kind == "compose":
            attr = "dir=both, arrowtail=diamond, arrowhead=vee"
        elif kind == "aggregate":
            attr = "dir=both, arrowtail=odiamond, arrowhead=vee, constraint=false"
        elif kind == "assoc":
            attr = "arrowhead=vee, constraint=false"
        else:
            attr = 'arrowhead=vee, style=dashed, color="#888888", constraint=false'
        out.append(f"  {s} -> {d} [{attr}{extra}];")
    out.append("}")
    return "\n".join(out) + "\n"


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(outdir, exist_ok=True)
    puml = os.path.join(outdir, "diagramme_classes.puml")
    dot = os.path.join(outdir, "diagramme_classes.dot")
    open(puml, "w", encoding="utf-8").write(emit_puml())
    open(dot, "w", encoding="utf-8").write(emit_dot())
    if shutil.which("dot"):
        for fmt in ("svg", "png"):
            extra = ["-Gdpi=100"] if fmt == "png" else []
            subprocess.run(["dot", f"-T{fmt}", *extra, dot, "-o", os.path.join(outdir, f"diagramme_classes.{fmt}")],
                           check=True)


if __name__ == "__main__":
    main()
