#pragma once
#include "Image.hpp"

// Numérotation des images, identique sur les deux cœurs. [CM4 + CM7]
// Le M4 envoie « image n°3 » dans la Scene, le M7 retrouve l'image n°3 dans sa propre copie :
// chaque programme a ses images dans sa propre mémoire Flash, un pointeur ne servirait à rien.
namespace assets {

constexpr int IMAGE_COUNT = 7;
int indexOf(const Image& image);  // -1 si l'image est inconnue
const Image& imageAt(int index);

}  // namespace assets
