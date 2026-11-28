
// ================================================================================
// Telegram community:
// Bot: @imguisource_bot
// ImGui Source: @ImGui_Source_FIXNEY
// shit src 🧨: @il2cpp_src
// ================================================================================

#pragma once
#include "imgui.h"

#include <cstddef>


struct texture
{
    ImTextureID id     = 0;
    int         width  = 0;
    int         height = 0;
    ImVec2      uv0 = {0.f, 0.f};
    ImVec2      uv1 = {1.f, 1.f};

    explicit operator bool() const { return id != 0; }
};

namespace textures
{
    void initialize();
    texture load_rgba(const unsigned char* pixels, int width, int height);
    void release_all();

    // Photos from assets/ get a full mip chain, so they stay clean when drawn smaller than the file.
    texture load(const char* asset);

    // Embedded PNG bytes. Icons are drawn at exactly their pixel size, so they get no mips
    // (mip levels would blur them).
    texture load_from_memory(const unsigned char* data, size_t size);
}
