#pragma once
#include "Colors.h"
#include "ComicWidgets.h"
#include "ComicAssets.h"

namespace lite_comic {
inline void Frame(ImDrawList* draw, ImRect rect, ImU32 fill, float scale) {
    using namespace Comic::Detail;
    const float cut = 16.f * scale;
    ImRect shadow = rect;
    shadow.Expand(-2.f * scale);
    Polygon(draw, shadow, IM_COL32(0,0,0,153), cut);
    rect.Max -= ImVec2(3,3) * scale;
    Polygon(draw, rect, lite_colors::Ink, cut);
    rect.Expand(-4.f * scale);
    Polygon(draw, rect, lite_colors::Section, cut * .75f);
    rect.Expand(-3.f * scale);
    Polygon(draw, rect, lite_colors::Ink, cut * .65f);
    rect.Expand(-3.f * scale);
    Polygon(draw, rect, fill, cut * .5f);
}
inline bool Inside(ImRect rect, ImVec2 point, float cut) {
    if (!rect.Contains(point)) return false;
    return point.x + point.y >= rect.Min.x + rect.Min.y + cut &&
        point.x + point.y <= rect.Max.x + rect.Max.y - cut &&
        point.x - point.y <= rect.Max.x - rect.Min.y - cut &&
        point.y - point.x <= rect.Max.y - rect.Min.x - cut;
}
inline void Halftone(ImDrawList* draw, ImRect rect, float scale, ImU32 color, bool reverse=false) {
    const float pitch = 8.f * scale;
    const int columns = ImMin(42, static_cast<int>(rect.GetWidth() / pitch));
    const int rows = ImMin(18, static_cast<int>(rect.GetHeight() / pitch));
    for (int row=0; row<rows; ++row) for (int column=0; column<columns; ++column) {
        const float strength = ImClamp((float(column) / ImMax(1,columns-1) +
            float(row) / ImMax(1,rows-1)) * .5f, 0.f, 1.f);
        const ImVec2 point(rect.Min.x + (column + .5f + (row&1)*.35f)*pitch,
            rect.Min.y + (row+.5f)*pitch);
        if (!Inside(rect,point,8.f*scale)) continue;
        const float radius = (.45f + (reverse ? 1.f-strength : strength)*2.1f)*scale;
        draw->AddCircleFilled(point,radius,Comic::Detail::Color(color),8);
    }
}
inline void Fragments(ImDrawList* draw, ImRect rect, float scale, bool lower=false) {
    const auto point=[&](float x,float y) {
        return lower ? ImVec2(rect.Max.x-x*scale,rect.Max.y-y*scale) :
            ImVec2(rect.Min.x+x*scale,rect.Min.y+y*scale);
    };
    draw->AddTriangleFilled(point(0,0),point(122,0),point(0,67),Comic::Detail::Color(lite_colors::Accent));
    draw->AddTriangleFilled(point(6,4),point(87,4),point(6,32),Comic::Detail::Color(lite_colors::Section));
    draw->AddTriangleFilled(point(19,38),point(95,5),point(53,35),Comic::Detail::Color(lite_colors::Ink));
    draw->AddTriangleFilled(point(0,55),point(64,28),point(0,72),Comic::Detail::Color(lite_colors::Ink));
}
inline void Title(ImDrawList* draw, ImRect rect, const char* text, float size, ImU32 color) {
    Comic::Detail::Lettering(draw,rect,text,size,color,true);
}
inline void ShellDecoration(ImDrawList* draw, ImRect rect, float scale) {
    const float y=rect.Min.y+64.f*scale;
    const ImU32 cream=Comic::Detail::Color(lite_colors::Section);
    const ImU32 magenta=Comic::Detail::Color(lite_colors::Accent);
    draw->AddTriangleFilled({rect.Max.x-190.f*scale,rect.Min.y+10.f*scale},
        {rect.Max.x-10.f*scale,rect.Min.y+10.f*scale},{rect.Max.x-10.f*scale,y-8.f*scale},magenta);
    Halftone(draw,{{rect.Max.x-270.f*scale,rect.Min.y+10.f*scale},
        {rect.Max.x-14.f*scale,y-6.f*scale}},scale,lite_colors::Accent);
    draw->AddLine({rect.Min.x+12.f*scale,y},{rect.Max.x-12.f*scale,y},cream,2.f*scale);
    draw->AddTriangleFilled({rect.Max.x-40.f*scale,rect.Min.y+16.f*scale},
        {rect.Max.x-13.f*scale,rect.Min.y+12.f*scale},{rect.Max.x-110.f*scale,y-14.f*scale},
        Comic::Detail::Color(lite_colors::Ink));
    const ImRect corner({rect.Max.x-150.f*scale,rect.Max.y-122.f*scale},
        {rect.Max.x-14.f*scale,rect.Max.y-14.f*scale});
    Halftone(draw,corner,scale,(lite_colors::Accent & ~IM_COL32_A_MASK) | (95u << IM_COL32_A_SHIFT));
    draw->AddTriangleFilled({rect.Min.x+120.f*scale,rect.Max.y-11.f*scale},
        {rect.Min.x+183.f*scale,rect.Max.y-28.f*scale},{rect.Min.x+165.f*scale,rect.Max.y-11.f*scale},cream);
}
}
