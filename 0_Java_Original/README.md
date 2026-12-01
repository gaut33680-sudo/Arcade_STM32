# 0_Java_Original : le projet Java d'origine (sur PC)

Le code Java écrit pour le cours « L'approche objet », **avant** la conversion en C++ pour la carte
STM32H747I-DISCO. Pong, Space Invaders et Pacman dans un seul programme, avec un menu (Swing).

```bash
javac *.java
java Main
```

Commandes : flèches (ou ZQSD) pour se déplacer, ESPACE pour tirer (Space Invaders), P pause,
R recommencer, Entrée rejouer.

Chaque classe Java a son équivalent C++ dans `../1_Base/Game` (même nom, même rôle) : c'est ce
qui permet de comparer directement les deux langages. Les threads Java (`Thread`, `synchronized`,
`KeyListener`) sont remplacés par la superboucle (1_Base), les deux cœurs (2_MultiCoeur) ou les
tâches FreeRTOS (3_FreeRTOS).
