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
    // Focus the crop on the eye; inset UVs by half a texel to avoid neighboring atlas pixels.
    const float tx=(eyeUv1.x-eyeUv0.x)/eyeWidth*.5f, ty=(eyeUv1.y-eyeUv0.y)/eyeHeight*.5f;
    ImVec2 uv0(eyeUv0.x+tx,eyeUv0.y+ty),uv1(eyeUv1.x-tx,eyeUv1.y-ty);
    const float sourceAspect = static_cast<float>(eyeWidth) / eyeHeight;
    const float targetAspect = bounds.GetWidth() / bounds.GetHeight();
    if (targetAspect > sourceAspect) {
        const float span=uv1.y-uv0.y, keep=sourceAspect/targetAspect;
        const float start=ImClamp(.53f-keep*.5f,0.f,1.f-keep), origin=uv0.y;
        uv0.y=origin+span*start; uv1.y=origin+span*(start+keep);
    } else {
        const float span=uv1.x-uv0.x, keep=targetAspect/sourceAspect;
        const float start=ImClamp(.64f-keep*.5f,0.f,1.f-keep), origin=uv0.x;
        uv0.x=origin+span*start; uv1.x=origin+span*(start+keep);
    }
    draw->AddImage(ImGui::GetIO().Fonts->TexID, bounds.Min, bounds.Max, uv0, uv1, tint);
}
}
