#pragma once
#include "../ImGui/imgui.h"
#include <cstddef>
#include "Horizon.h"
#include "ComicWidgets.h"

extern "C" {
extern const unsigned char lite_body_start[], lite_body_end[];
extern const unsigned char lite_title_start[], lite_title_end[];
extern const unsigned char lite_icons_start[], lite_icons_end[];
}

namespace lite_fonts {
struct Fonts { ImFont* body; ImFont* title; };
inline Fonts Load(ImFontAtlas& atlas, const void* body, std::size_t bodySize,
                  const void* title, std::size_t titleSize,
                  const void* icons, std::size_t iconsSize) {
    shai_lite::artwork.reserve(atlas);
    atlas.TexDesiredWidth = 1024;
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false;
    config.OversampleH = config.OversampleV = 1;
    config.PixelSnapH = true;
    auto* regular = atlas.AddFontFromMemoryTTF(const_cast<void*>(body), static_cast<int>(bodySize), 21.f,
        &config, atlas.GetGlyphRangesDefault());
    auto* heading = atlas.AddFontFromMemoryTTF(const_cast<void*>(title), static_cast<int>(titleSize), 32.f,
        &config, atlas.GetGlyphRangesDefault());
    Comic::GetTheme().body_font = regular;
    Comic::GetTheme().comic_font = heading;
    Comic::GetTheme().bold_font = heading;
    return {regular, heading};
}
inline bool Build(ImFontAtlas& atlas) {
    if (!atlas.Build()) return false;
    return shai_lite::artwork.paint(atlas);
}
}



