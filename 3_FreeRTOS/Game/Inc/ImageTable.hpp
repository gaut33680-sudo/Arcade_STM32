#pragma once
#include "Image.hpp"

// Numérotation des images : la Scene désigne une image par son numéro (1 octet).
namespace assets {

constexpr int IMAGE_COUNT = 7;
int indexOf(const Image& image);  // -1 si l'image est inconnue
const Image& imageAt(int index);

}  // namespace assets
