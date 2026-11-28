
// ================================================================================
// Source provider: @imguisource_bot
// Channel: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Channel: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#include "helpers/draw.h"
#include "theme/colors.h"

#include "imgui_internal.h"


namespace draw
{
    void gradient_rect(ImDrawList* dl, const rect& r, ImU32 from, ImU32 to, float rounding, direction dir, ImDrawFlags flags)
    {
        // Draw a white shape, then recolor its vertices along the axis. Anti-aliased edge vertices
        // keep their coverage, so rounded corners stay smooth.
        const int first = dl->VtxBuffer.Size;
        dl->AddRectFilled(r.min, r.max, IM_COL32_WHITE, rounding, flags);

        const bool  horizontal = dir == direction::horizontal;
        const float start      = horizontal ? r.min.x : r.min.y;
        const float length     = ImMax(horizontal ? r.width() : r.height(), 1.f);

        for (int i = first; i < dl->VtxBuffer.Size; ++i)
        {
            ImDrawVert& v = dl->VtxBuffer[i];
            const float t        = ImSaturate(((horizontal ? v.pos.x : v.pos.y) - start) / length);
            const float coverage = (float)((v.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.f;
            v.col = colors::with_alpha(colors::mix(from, to, t), coverage);
        }
    }

    void shadow(ImDrawList* dl, const rect& r, float rounding, ImU32 color, float spread, ImVec2 offset)
    {
        constexpr int layers = 4;
        for (int i = layers; i >= 1; --i)
        {
            const float t = (float)i / layers;
            const ImVec2 grow(spread * t, spread * t);
            dl->AddRectFilled(r.min - grow + offset, r.max + grow + offset,
                              colors::with_alpha(color, (1.f - t) * (1.f - t) * 0.16f), rounding + spread * t);
        }
    }

    void image_cover(ImDrawList* dl, const texture& tex, const rect& r, ImU32 tint)
    {
        if (!tex)
            return;

        const float box_aspect   = r.width() / r.height();
        const float image_aspect = (float)tex.width / (float)tex.height;
        ImVec2 visible(1.f, 1.f);
        if (image_aspect > box_aspect) visible.x = box_aspect / image_aspect;
        else                           visible.y = image_aspect / box_aspect;

        const ImVec2 uv0 = (ImVec2(1.f, 1.f) - visible) * 0.5f;
        const ImVec2 span = tex.uv1 - tex.uv0;
        dl->AddImage(tex.id, r.min, r.max, tex.uv0 + uv0 * span, tex.uv0 + (uv0 + visible) * span, tint);
    }

    void image_contain(ImDrawList* dl, const texture& tex, const rect& r, ImU32 tint)
    {
        if (!tex)
            return;
        const float  scale = ImMin(r.width() / (float)tex.width, r.height() / (float)tex.height);
        const ImVec2 size  = ImFloor(ImVec2((float)tex.width, (float)tex.height) * scale);
        const ImVec2 min   = ImFloor(r.center() - size * 0.5f);
        dl->AddImage(tex.id, min, min + size, tex.uv0, tex.uv1, tint);
    }

    void round_corners(ImDrawList* dl, const rect& r, float radius, ImU32 background)
    {
        const int    segments = ImMax(8, dl->_CalcCircleAutoSegmentCount(radius) / 4);
        const float  fringe   = 0.5f * dl->_FringeScale;
        const ImVec2 uv       = dl->_Data->TexUvWhitePixel;
        const ImU32  solid    = background;
        const ImU32  clear    = colors::with_alpha(background, 0.f);

        struct corner
        {
            ImVec2 point;    // the square corner
            ImVec2 center;   // center of the rounding arc
            float  angle;    // where the arc starts
        };
        const corner corners[] = {
            { r.min,                      r.min + ImVec2(radius, radius),                    IM_PI },
            { ImVec2(r.max.x, r.min.y),   ImVec2(r.max.x - radius, r.min.y + radius),        IM_PI * 1.5f },
            { r.max,                      r.max - ImVec2(radius, radius),                    0.f },
            { ImVec2(r.min.x, r.max.y),   ImVec2(r.min.x + radius, r.max.y - radius),        IM_PI * 0.5f },
        };

        for (const corner& c : corners)
        {
            // The corner point, then (outer, inner) pairs along the arc. Outer is solid, inner clear:
            // the band between them is the anti-aliasing.
            dl->PrimReserve(segments * 9, 1 + (segments + 1) * 2);
            const ImDrawIdx base = (ImDrawIdx)dl->_VtxCurrentIdx;
            dl->PrimWriteVtx(c.point, uv, solid);
            for (int i = 0; i <= segments; ++i)
            {
                const float  a = c.angle + IM_PI * 0.5f * (float)i / segments;
                const ImVec2 d(ImCos(a), ImSin(a));
                dl->PrimWriteVtx(c.center + d * (radius + fringe), uv, solid);
                dl->PrimWriteVtx(c.center + d * (radius - fringe), uv, clear);
            }
            for (int i = 0; i < segments; ++i)
            {
                const ImDrawIdx outer = (ImDrawIdx)(base + 1 + i * 2), inner = outer + 1;
                const ImDrawIdx outer_next = outer + 2, inner_next = outer + 3;
                dl->PrimWriteIdx(base);  dl->PrimWriteIdx(outer); dl->PrimWriteIdx(outer_next);
                dl->PrimWriteIdx(outer); dl->PrimWriteIdx(inner); dl->PrimWriteIdx(inner_next);
                dl->PrimWriteIdx(outer); dl->PrimWriteIdx(inner_next); dl->PrimWriteIdx(outer_next);
            }
        }
    }

    ImVec2 measure(ImFont* font, const char* text, const char* text_end)
    {
        return font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.f, text, text_end);
    }

    void text(ImDrawList* dl, ImFont* font, ImVec2 pos, ImU32 color, const char* text, const char* text_end)
    {
        // Snap to whole output pixels (on a high-DPI framebuffer those are finer than layout pixels).
        const float scale = ImGui::GetIO().DisplayFramebufferScale.x;
        dl->AddText(font, font->FontSize, ImFloor(pos * scale) / scale, color, text, text_end);
    }

    float cap_center(ImFont* font)
    {
        const ImFontGlyph* glyph = font->FindGlyphNoFallback('H');
        const float center = glyph ? (glyph->Y0 + glyph->Y1) * 0.5f : font->FontSize * 0.5f;
        return center;
    }

    void text(ImDrawList* dl, ImFont* font, const rect& r, ImU32 color, const char* label, float align_x)
    {
        const float width = measure(font, label).x;
        text(dl, font, ImVec2(r.min.x + (r.width() - width) * align_x, r.center().y - cap_center(font)), color, label);
    }
}
