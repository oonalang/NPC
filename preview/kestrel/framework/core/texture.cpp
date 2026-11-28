#include "core/texture.h"
#include "stb_image.h"
#include <array>
#include <cstring>

#ifndef YHANA_HEADLESS
#include <GLES3/gl3.h>
#endif

namespace {
constexpr int extent = 128;
unsigned atlas = 0;
int next_x = 1, next_y = 1, row_height = 0;
}

namespace textures {
void initialize() {
    next_x = next_y = 1;
    row_height = 0;
#ifdef YHANA_HEADLESS
    atlas = 1;
#else
    std::array<unsigned char, extent * extent * 4> empty{};
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, extent, extent, 0, GL_RGBA, GL_UNSIGNED_BYTE, empty.data());
#endif
}

void release_all() {
#ifndef YHANA_HEADLESS
    if (atlas) glDeleteTextures(1, &atlas);
#endif
    atlas = 0;
    next_x = next_y = 1;
    row_height = 0;
}

texture load_rgba(const unsigned char* pixels, int width, int height) {
    if (!atlas || !pixels || width < 1 || height < 1 || width + 2 > extent || height + 2 > extent) return {};
    if (next_x + width + 1 > extent) {
        next_x = 1;
        next_y += row_height + 2;
        row_height = 0;
    }
    if (next_y + height + 1 > extent) return {};
#ifndef YHANA_HEADLESS
    glBindTexture(GL_TEXTURE_2D, atlas);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, next_x, next_y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
#endif
    texture result;
    result.id = static_cast<ImTextureID>(atlas);
    result.width = width;
    result.height = height;
    result.uv0 = {float(next_x) / extent, float(next_y) / extent};
    result.uv1 = {float(next_x + width) / extent, float(next_y + height) / extent};
    next_x += width + 2;
    if (height > row_height) row_height = height;
    return result;
}

texture load(const char*) { return {}; }

texture load_from_memory(const unsigned char* data, size_t size) {
    if (!data || size > 1048576) return {};
    int width = 0, height = 0;
    unsigned char* pixels = stbi_load_from_memory(data, static_cast<int>(size), &width, &height, nullptr, 4);
    if (!pixels) return {};
    const texture result = load_rgba(pixels, width, height);
    stbi_image_free(pixels);
    return result;
}
}
