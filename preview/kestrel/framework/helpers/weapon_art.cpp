#include "helpers/weapon_art.h"
#include <array>

namespace {
texture item;
}

namespace weapon_art {
void load() {
    constexpr int width = 64, height = 24;
    std::array<unsigned char, width * height * 4> pixels{};
    for (int y = 3; y < height - 3; ++y) {
        for (int x = 10; x < width - 10; ++x) {
            const bool edge = x < 12 || x >= width - 12 || y < 5 || y >= height - 5;
            const int at = (y * width + x) * 4;
            pixels[at] = pixels[at + 1] = pixels[at + 2] = 255;
            pixels[at + 3] = edge ? 220 : 40;
        }
    }
    item = textures::load_rgba(pixels.data(), width, height);
}
const texture& skin(int, int) { return item; }
const texture& silhouette(int) { return item; }
}
