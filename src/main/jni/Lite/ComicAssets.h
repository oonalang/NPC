#pragma once
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include "../ImGui/stb_image.h"
#include <cstring>

namespace comic_assets {
inline constexpr int eyeWidth = 640, eyeHeight = 213;
inline constexpr unsigned char eyePng[]{
#include "ComicEyeData.inc"
};
inline int eyeRect = -1;
inline ImVec2 eyeUv0{}, eyeUv1{};

inline void Register(ImFontAtlas& atlas) {
    eyeRect = atlas.AddCustomRectRegular(eyeWidth, eyeHeight);
    eyeUv0 = eyeUv1 = {};
}
inline void Build(ImFontAtlas& atlas) {
    if (eyeRect < 0 || eyeRect >= atlas.CustomRects.Size) return;
    const auto* rect = atlas.GetCustomRectByIndex(eyeRect);
    if (!rect->IsPacked()) return;
    int width = 0, height = 0, channels = 0;
    auto* artwork = stbi_load_from_memory(eyePng, sizeof(eyePng), &width, &height, &channels, 4);
    if (!artwork) return;
    if (width == eyeWidth && height == eyeHeight) {
        unsigned char* pixels = nullptr;
        int atlasWidth = 0, atlasHeight = 0;
        atlas.GetTexDataAsRGBA32(&pixels, &atlasWidth, &atlasHeight);
        for (int row = 0; row < height; ++row)
            std::memcpy(pixels + ((rect->Y + row) * atlasWidth + rect->X) * 4,
                artwork + row * width * 4, static_cast<std::size_t>(width) * 4);
        atlas.CalcCustomRectUV(rect, &eyeUv0, &eyeUv1);
    }
    stbi_image_free(artwork);
}
inline void DrawEye(ImDrawList* draw, ImRect bounds, ImU32 tint = IM_COL32_WHITE) {
    if (!draw || eyeUv1.x <= eyeUv0.x || bounds.GetWidth() <= 0 || bounds.GetHeight() <= 0) return;
    // Center-crop the horizontal illustration to fit each header without stretching the eye.
    ImVec2 uv0 = eyeUv0, uv1 = eyeUv1;
    const float sourceAspect = static_cast<float>(eyeWidth) / eyeHeight;
    const float targetAspect = bounds.GetWidth() / bounds.GetHeight();
    if (targetAspect > sourceAspect) {
        const float crop = (1.f - sourceAspect / targetAspect) * .5f * (uv1.y - uv0.y);
        uv0.y += crop; uv1.y -= crop;
    } else {
        const float crop = (1.f - targetAspect / sourceAspect) * .5f * (uv1.x - uv0.x);
        uv0.x += crop; uv1.x -= crop;
    }
    draw->AddImage(ImGui::GetIO().Fonts->TexID, bounds.Min, bounds.Max, uv0, uv1, tint);
}
}
