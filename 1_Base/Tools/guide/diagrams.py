import subprocess

FONT = "DejaVu Sans"
COMMON = f'graph [fontname="{FONT}", bgcolor="white", pad=0.2]; node [fontname="{FONT}", fontsize=12]; edge [fontname="{FONT}", fontsize=10, color="#444444"];'

BLUE, GREEN, ORANGE, PINK, VIOLET, GREY = "#C9D8F0", "#D5E8C4", "#FFE0B8", "#F7CCD6", "#DCD5F5", "#E6E6E6"

def render(name, src):
    open(f"{name}.dot", "w").write(src)
    subprocess.run(["dot", "-Tpng", "-Gdpi=200", f"{name}.dot", "-o", f"{name}.png"], check=True)

# 1. Vue d'ensemble -----------------------------------------------------------------------
render("overview", f'''digraph G {{ {COMMON} rankdir=TB; nodesep=0.45; ranksep=0.55;
node [shape=box, style="rounded,filled", fillcolor="{BLUE}", margin="0.18,0.1", fontsize=15]; edge [fontsize=13];
joy [label="Joystick + boutons\\nWAKEUP / SEL", fillcolor="{GREY}", shape=box3d];
inp [label="platform::inputRead()", fillcolor="{GREY}"];
ctl [label="Controller", fillcolor="{GREEN}"];
fac [label="GameFactory", fillcolor="{BLUE}"];
game [label="Game\\n(Pong, Spaceinvaders ou PacmanGame)", fillcolor="{ORANGE}"];
view [label="View", fillcolor="{GREEN}"];
cvs [label="Canvas (dessin)", fillcolor="{GREY}"];
disp [label="platform : double tampon", fillcolor="{GREY}"];
lcd [label="Écran LCD 800 x 480", fillcolor="{GREY}", shape=box3d];
{{ rank=same; joy; inp; ctl; fac; }}
{{ rank=same; lcd; disp; cvs; view; }}
joy -> inp -> ctl;
ctl -> fac [label=" createGame(type)", style=dashed];
ctl -> game [label=" moveLeft(), action(),\\n togglePlayPause()..."];
fac -> game [label=" construit", style=dashed];
game -> view [label=" notifyObserver()\\n (patron Observateur)", color="#B03030", fontcolor="#B03030"];
lcd -> disp -> cvs -> view [dir=back];
}}''')

# 2. Boucle principale --------------------------------------------------------------------
render("loop", f'''digraph G {{ {COMMON} rankdir=TB; nodesep=0.3; ranksep=0.3;
node [shape=box, style="rounded,filled", fillcolor="{BLUE}", margin="0.18,0.08", fontsize=15]; edge [fontsize=13];
start [label="Arcade::step(maintenant)\\nappelée en boucle, sans fin", fillcolor="{GREEN}"];
q1 [label="33 ms écoulées depuis\\nla dernière lecture ?", shape=diamond, fillcolor="{GREY}"];
poll [label="controller.poll()\\nlit le joystick et les boutons,\\nagit sur le jeu ou le menu"];
q2 [label="une partie\\nest en cours ?", shape=diamond, fillcolor="{GREY}"];
step [label="game.step()\\n• tick() toutes les 10 / 15 / 36 ms (règles du jeu)\\n• onStep() : ennemis, missiles", fillcolor="{ORANGE}"];
q3 [label="16 ms écoulées et\\nl'image a changé ?", shape=diamond, fillcolor="{GREY}"];
draw [label="view.render()\\neffacer, décor, entités,\\nscore, vies, message", fillcolor="{GREEN}"];
show [label="afficher la nouvelle image\\nau prochain balayage de l'écran"];
start -> q1;
q1 -> poll [label=" oui"]; q1 -> q2 [label=" non"];
poll -> q2;
q2 -> step [label=" oui"]; q2 -> q3 [label=" non (menu)"];
step -> q3;
q3 -> draw [label=" oui"]; q3 -> start [label=" non", constraint=false];
draw -> show;
show -> start [constraint=false];
}}''')

# 3. États d'une partie -------------------------------------------------------------------
render("states", f'''digraph G {{ {COMMON} rankdir=TB; nodesep=0.6; ranksep=0.55;
node [shape=box, style="rounded,filled", fillcolor="{BLUE}", margin="0.2,0.1", fontsize=15]; edge [fontsize=13];
menu [label="MENU", fillcolor="{GREEN}"];
ready [label="READY\\n(1,2 s)"];
play [label="PLAY", fillcolor="{ORANGE}"];
pause [label="PAUSE"];
lost [label="LOST\\n« GAME OVER »", fillcolor="{PINK}"];
win [label="WIN\\n« YOU WIN ! »", fillcolor="{GREEN}"];
menu -> ready [label="SEL ou WAKEUP"];
ready -> play [label="délai écoulé"];
play -> pause [label="SEL court"];
pause -> play [label="SEL court"];
play -> ready [label="vie perdue\\n(il en reste)"];
play -> lost [label="plus de vie"];
play -> win [label="objectif atteint"];
lost -> ready [label="SEL ou WAKEUP\\n(rejouer)"];
win -> ready [label="SEL ou WAKEUP\\n(rejouer)"];
any [label="n'importe quel état\\nd'une partie", shape=note, fillcolor="{GREY}", fontsize=13];
{{ rank=same; any; menu; }}
{{ rank=same; pause; lost; win; }}
any -> menu [label="SEL long (1,5 s)", style=dashed];
}}''')

# 4. Hiérarchie simplifiée ----------------------------------------------------------------
render("hierarchy", f'''digraph G {{ {COMMON} rankdir=TB; nodesep=0.25; ranksep=0.45;
node [shape=box, style="filled", fillcolor="{BLUE}", margin="0.12,0.06"];
edge [arrowhead=onormal, arrowsize=1.1, dir=back, arrowtail=onormal];
Observer [label=<<I>Observer</I><BR/><FONT POINT-SIZE="9">interface</FONT>>];
Observable [label=<<I>Observable</I>>];
Entity; Game [label=<<I>Game</I><BR/><FONT POINT-SIZE="9">abstraite</FONT>>];
Maze [fillcolor="{VIOLET}"];
Sprite [label=<Sprite<BR/><FONT POINT-SIZE="9">raquette, vaisseau</FONT>>];
GridEntity [label=<<I>GridEntity</I><BR/><FONT POINT-SIZE="9">case par case</FONT>>];
Bullet [fillcolor="{PINK}"];
Pacman [fillcolor="{VIOLET}"]; Ghost [fillcolor="{VIOLET}"];
Pong [fillcolor="{ORANGE}"]; Spaceinvaders [fillcolor="{PINK}"]; PacmanGame [fillcolor="{VIOLET}"];
Enemies [label=<<I>Enemies&lt;T, N&gt;</I><BR/><FONT POINT-SIZE="9">groupe d'ennemis</FONT>>];
Invaders [fillcolor="{PINK}"]; Ghosts [fillcolor="{VIOLET}"];
View [fillcolor="{GREEN}"];
Observer -> View [style=dashed];
Observable -> Entity; Observable -> Game; Observable -> Maze;
Entity -> Sprite; Entity -> Bullet; Entity -> GridEntity;
GridEntity -> Pacman; GridEntity -> Ghost;
Game -> Pong; Game -> Spaceinvaders; Game -> PacmanGame;
Enemies -> Invaders; Enemies -> Ghosts;
}}''')

# 5. Qui contient quoi --------------------------------------------------------------------
render("contents", f'''digraph G {{ {COMMON} rankdir=TB; nodesep=0.2; ranksep=0.45; fontsize=20;
node [shape=box, style="rounded,filled", margin="0.12,0.06", fontsize=18];
edge [dir=both, arrowtail=diamond, arrowhead=vee];
subgraph cluster_p {{ label="Pong"; style="rounded,filled"; fillcolor="#FFF6EA"; color="#E0C090";
  Pong [fillcolor="{ORANGE}"]; ball [label="balle\\n(Entity)", fillcolor="{BLUE}"]; paddle [label="raquette\\n(Sprite)", fillcolor="{BLUE}"];
  Pong -> ball; Pong -> paddle; }}
subgraph cluster_s {{ label="Space Invaders"; style="rounded,filled"; fillcolor="#FCF1F4"; color="#E0A8B8";
  SI [label="Spaceinvaders", fillcolor="{PINK}"]; ship [label="vaisseau\\n(Sprite)", fillcolor="{BLUE}"];
  inv [label="Invaders\\n10 envahisseurs\\n(Entity)", fillcolor="{PINK}"]; bul [label="missiles\\n(Pool de 16 Bullet)", fillcolor="{PINK}"];
  SI -> ship; SI -> inv; SI -> bul; }}
subgraph cluster_m {{ label="Pacman"; style="rounded,filled"; fillcolor="#F4F2FC"; color="#B8B0E0";
  PG [label="PacmanGame", fillcolor="{VIOLET}"]; maze [label="Maze\\n(labyrinthe, gommes)", fillcolor="{VIOLET}"];
  pac [label="Pacman\\n(GridEntity)", fillcolor="{VIOLET}"]; gh [label="Ghosts\\n4 fantômes (Ghost)", fillcolor="{VIOLET}"];
  PG -> maze; PG -> pac; PG -> gh; }}
}}''')

# 6. Double tampon ------------------------------------------------------------------------
render("buffers", f'''digraph G {{ {COMMON} rankdir=LR; nodesep=0.4; ranksep=0.5; fontsize=18;
node [shape=box, style="rounded,filled", margin="0.15,0.08", fontsize=17]; edge [fontsize=15];
cpu [label="Processeur\\n(View + Canvas)", fillcolor="{GREEN}"];
dma [label="DMA2D\\n(effacement rapide)", fillcolor="{GREY}"];
subgraph cluster_sd {{ label="SDRAM externe (32 Mo)"; style="rounded,filled"; fillcolor="#F6F6F6"; color="#AAAAAA";
  a [label="Tampon A\\n800x480 pixels\\n(affiché)", fillcolor="{BLUE}"];
  b [label="Tampon B\\n800x480 pixels\\n(en cours de dessin)", fillcolor="{ORANGE}"]; }}
ltdc [label="LTDC + DSI\\n(lit le tampon affiché\\n~60 fois par seconde)", fillcolor="{GREY}"];
lcd [label="Écran", fillcolor="{GREY}", shape=box3d];
cpu -> b [label=" dessine"]; dma -> b [label=" efface"];
a -> ltdc [label=" lu"]; ltdc -> lcd;
b -> a [label=" échange au retour\\n de balayage (VBR)", style=dashed, dir=both];
}}''')
