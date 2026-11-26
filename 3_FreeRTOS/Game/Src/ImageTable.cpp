#include "ImageTable.hpp"
#include "Images.hpp"

namespace assets {
namespace {
const Image* const TABLE[IMAGE_COUNT] = {&BALL, &PADDLE, &SHIP, &INVADER, &SHOOT, &PACMAN, &GHOST};
}

int indexOf(const Image& image) {
    for (int i = 0; i < IMAGE_COUNT; ++i) {
        if (TABLE[i] == &image) return i;
    }
    return -1;
}

const Image& imageAt(int index) { return *TABLE[index]; }

}  // namespace assets
