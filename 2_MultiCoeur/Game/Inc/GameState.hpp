#pragma once

// GameState.java : états d'une partie (communs aux 3 jeux). [CM4 + CM7]
// Dans son propre fichier car les deux cœurs en ont besoin : le M4 (le jeu) et le M7 (le dessin).
enum class GameState : unsigned char { Ready, Play, Pause, Lost, Win };
