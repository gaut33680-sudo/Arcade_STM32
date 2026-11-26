#pragma once

// GameState.java : états d'une partie (communs aux 3 jeux).
// Dans son propre fichier car le jeu et le dessin (Renderer) en ont besoin.
enum class GameState : unsigned char { Ready, Play, Pause, Lost, Win };
