#pragma once

#include "../ImGui/imgui_internal.h"
#include "../ImGui/stb_image.h"
#include <cstring>

namespace ultima_artwork {

inline constexpr int width = 284;
inline constexpr int height = 416;
inline int portraitRect = -1;
inline ImVec2 uvMin{}, uvMax{};

inline void Register(ImFontAtlas& atlas)
{
    portraitRect = atlas.AddCustomRectRegular(width, height);
    uvMin = uvMax = {};
}

inline void Build(ImFontAtlas& atlas)
{
    if (portraitRect < 0 || portraitRect >= atlas.CustomRects.Size)
        return;
    const ImFontAtlasCustomRect* rect = atlas.GetCustomRectByIndex(portraitRect);
    if (!rect->IsPacked())
        return;
    static constexpr unsigned char jpeg[]{
#include "../Assets/UltimaPortrait.inc"
    };
    int imageWidth = 0, imageHeight = 0;
    unsigned char* image = stbi_load_from_memory(jpeg, sizeof(jpeg), &imageWidth, &imageHeight, nullptr, 4);
    if (image && imageWidth == width && imageHeight == height) {
        unsigned char* pixels = nullptr;
        int atlasWidth = 0, atlasHeight = 0;
        atlas.GetTexDataAsRGBA32(&pixels, &atlasWidth, &atlasHeight);
        if (pixels) {
            for (int y = 0; y < height; ++y) {
                std::memcpy(pixels + 4 * ((rect->Y + y) * atlasWidth + rect->X),
                            image + 4 * y * width, 4 * width);
            }
            atlas.CalcCustomRectUV(rect, &uvMin, &uvMax);
            const ImVec2 padding(.5f / atlasWidth, .5f / atlasHeight);
            uvMin += padding;
            uvMax -= padding;
        }
    }
    stbi_image_free(image);
}

inline void Draw(ImDrawList* draw, ImRect bounds, ImU32 ink)
{
    if (uvMax.x <= uvMin.x || bounds.GetWidth() <= 0 || bounds.GetHeight() <= 0)
        return;
    const float imageRatio = float(width) / height;
    const float canvasRatio = bounds.GetWidth() / bounds.GetHeight();
    ImVec2 lo = uvMin, hi = uvMax;
    if (canvasRatio < imageRatio) {
        const float trim = (1.f - canvasRatio / imageRatio) * (hi.x - lo.x);
        lo.x += trim * .28f;
        hi.x -= trim * .72f;
    } else {
        const float trim = (1.f - imageRatio / canvasRatio) * .5f * (hi.y - lo.y);
        lo.y += trim;
        hi.y -= trim;
    }
    draw->AddImage(ImGui::GetIO().Fonts->TexID, bounds.Min, bounds.Max, lo, hi, ink);
}

} // namespace ultima_artwork
