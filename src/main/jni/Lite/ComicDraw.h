#pragma once
#include "Colors.h"
#include "ComicWidgets.h"
#include "ComicAssets.h"

namespace Comic { namespace Detail {
inline void HeaderSlanted(ImDrawList* draw, ImRect rect, ImU32 fill, bool shadow = true) {
    if(rect.GetWidth()<=Px(4)||rect.GetHeight()<=Px(3))return;
    const float skew=ImMin(Px(13),rect.GetWidth()*.16f),cut=ImMin(Px(3),rect.GetHeight()*.14f);
    ImVec2 points[]={{rect.Min.x+skew,rect.Min.y},{rect.Max.x-cut,rect.Min.y},
        {rect.Max.x,rect.Min.y+cut},{rect.Max.x-skew,rect.Max.y},
        {rect.Min.x+cut,rect.Max.y},{rect.Min.x,rect.Max.y-cut}};
    if(shadow){ImVec2 shifted[6];for(int i=0;i<6;++i)shifted[i]=Add(points[i],{Px(3),Px(3)});
        draw->AddConvexPolyFilled(shifted,6,Color(GetTheme().outline));}
    draw->AddConvexPolyFilled(points,6,Color(fill));
    draw->AddPolyline(points,6,Color(GetTheme().outline),ImDrawFlags_Closed,Px(3));
    const ImVec2 edge[]={{rect.Min.x+Px(5),rect.Max.y-Px(4)},{rect.Min.x+skew+Px(2),rect.Min.y+Px(3)},{rect.Max.x-Px(6),rect.Min.y+Px(3)}};
    draw->AddPolyline(edge,3,Color(GetTheme().cream,.64f),0,Px(1.25f));
}
inline void HeaderLettering(ImDrawList* draw, ImRect rect, const char* label, float size,
                      ImU32 color, bool italic = false) {
    if (rect.GetWidth() <= 0 || rect.GetHeight() <= 0) return;
    ImFont* font = italic && GetTheme().comic_font ? GetTheme().comic_font : Bold();
    float fontSize = ImMin(Px(size),rect.GetHeight()*1.12f), spacing = Px(.7f);
    float width = LetterWidth(label, fontSize, font, spacing);
    const float fit = ImMin(1.f, rect.GetWidth() / ImMax(1.f, width + (italic ? fontSize * .15f : 0.f)));
    fontSize *= fit;
    spacing *= fit;
    if (fit != 1.f) width = LetterWidth(label, fontSize, font, spacing);
    ImVec2 pos(rect.Min.x + (rect.GetWidth() - width) * .5f,
        rect.Min.y + (rect.GetHeight() - fontSize) * .5f);
    draw->PushClipRect(rect.Min, rect.Max, true);
    const char* text = label;
    const char* end = TextEnd(label);
    while (text < end) {
        unsigned codepoint;
        const int count = ImTextCharFromUtf8(&codepoint, text, end);
        if (count <= 0) break;
        char upper[2] = {0, 0};
        const char* glyphText = text;
        const char* glyphEnd = text + count;
        if (codepoint >= 'a' && codepoint <= 'z') {
            upper[0] = static_cast<char>(codepoint - ('a' - 'A'));
            codepoint = static_cast<unsigned>(upper[0]);
            glyphText = upper;
            glyphEnd = upper + 1;
        }
        const int first = draw->VtxBuffer.Size;
        draw->AddText(font, fontSize, pos, Color(color), glyphText, glyphEnd);
        if (!GetTheme().bold_font && !(italic && GetTheme().comic_font))
            draw->AddText(font, fontSize, Add(pos, {Px(.4f), 0}), Color(color), glyphText, glyphEnd);
        if (italic) for (int index = first; index < draw->VtxBuffer.Size; ++index)
            draw->VtxBuffer[index].pos.x += (pos.y + fontSize - draw->VtxBuffer[index].pos.y) * (GetTheme().comic_font ? .035f : .16f);
        const ImFontGlyph* glyph = font->FindGlyph(static_cast<ImWchar>(codepoint));
        pos.x += (glyph ? glyph->AdvanceX * fontSize / font->FontSize : 0.f) + spacing;
        text += count;
    }
    draw->PopClipRect();
}
} }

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
inline void Halftone(ImDrawList* draw, ImRect rect, float scale, ImU32 color, bool reverse=false, float slant=0.f) {
    const float pitch = 8.f * scale;
    const int columns = ImMin(42, static_cast<int>(rect.GetWidth() / pitch));
    const int rows = ImMin(18, static_cast<int>(rect.GetHeight() / pitch));
    for (int row=0; row<rows; ++row) for (int column=0; column<columns; ++column) {
        const float strength = ImClamp((float(column) / ImMax(1,columns-1) +
            float(row) / ImMax(1,rows-1)) * .5f, 0.f, 1.f);
        const ImVec2 point(rect.Min.x + (column + .5f + (row&1)*.35f)*pitch,
            rect.Min.y + (row+.5f)*pitch);
        if (!Inside(rect,point,8.f*scale)) continue;
        const float vertical=(point.y-rect.Min.y)/ImMax(1.f,rect.GetHeight());
        if(point.x<rect.Min.x+(1.f-vertical)*rect.GetWidth()*slant) continue;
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
inline void HeaderHalftone(ImDrawList* draw, ImRect rect, float scale, ImU32 color, bool reverse=false) {
    const float pitch = 8.f * scale;
    const int columns = ImMin(42, static_cast<int>(rect.GetWidth() / pitch));
    const int rows = ImMin(18, static_cast<int>(rect.GetHeight() / pitch));
    for (int row=0; row<rows; ++row) for (int column=0; column<columns; ++column) {
        const float strength = ImClamp((float(column) / ImMax(1,columns-1) +
            float(row) / ImMax(1,rows-1)) * .5f, 0.f, 1.f);
        const ImVec2 point(rect.Min.x + (column + .5f + (row&1)*.35f)*pitch,
            rect.Min.y + (row+.5f)*pitch);
        if (!Inside(rect,point,8.f*scale)) continue;
        const float radius = (.45f + (reverse ? 1.f-strength : strength)*2.8f)*scale;
        draw->AddCircleFilled(point,radius,Comic::Detail::Color(color),8);
    }
}
inline void HeaderTitle(ImDrawList* draw, ImRect rect, const char* text, float size, ImU32 color) {
    Comic::Detail::HeaderLettering(draw,rect,text,size,color,true);
}
inline void Slash(ImDrawList* draw,ImVec2 a,ImVec2 b,float w,ImU32 color) {
    const auto d=b-a;const float length=std::sqrt(d.x*d.x+d.y*d.y);
    if(length<.01f)return;
    const ImVec2 n(-d.y/length,d.x/length);
    const ImVec2 points[]={a+n*w*.5f,a+d*.12f-n*w*.5f,b-n*w*.08f,b+n*w*.05f};
    draw->AddConvexPolyFilled(points,4,Comic::Detail::Color(color));
}
inline void OutlinedTitle(ImDrawList* draw,ImRect rect,const char* text,float size,ImU32 color,float w) {
    const ImVec2 offsets[]={{-w,0},{w,0},{0,-w},{0,w},{w,w}};
    for(const auto& o:offsets)HeaderTitle(draw,Comic::Detail::Shift(rect,o.x,o.y),text,size,lite_colors::Ink);
    HeaderTitle(draw,rect,text,size,color);
}
inline void BrushBrand(ImDrawList* draw,ImRect bounds,float scale) {
    struct Stroke { float x0,y0,x1,y1,w0,w1; };
    static constexpr Stroke strokes[]={
        {37,5,15,9,8,10},{15,9,8,20,10,8},{8,20,29,24,8,10},
        {29,24,20,38,10,9},{20,38,1,43,9,5},
        {53,4,40,44,11,9},{77,2,63,42,11,9},{47,24,70,20,9,8},
        {78,43,103,3,10,9},{103,3,107,41,9,10},{88,28,106,25,8,7},
        {119,8,149,3,7,5},{136,5,123,43,11,10},{111,46,140,40,5,8}
    };
    const float unit=ImMin(bounds.GetWidth()/158.f,bounds.GetHeight()/55.f);
    if(unit<.27f*scale){OutlinedTitle(draw,bounds,"SHAI",49,lite_colors::Section,scale);return;}
    const ImVec2 origin=bounds.GetCenter()-ImVec2(75,24)*unit;
    auto layer=[&](float extra,ImVec2 shift,ImU32 color){
        for(const auto& stroke:strokes){
            const ImVec2 a=origin+ImVec2(stroke.x0,stroke.y0)*unit+shift,b=origin+ImVec2(stroke.x1,stroke.y1)*unit+shift;
            const ImVec2 d=b-a;
            const float length=std::sqrt(d.x*d.x+d.y*d.y);
            if(length<=0)continue;
            const ImVec2 n(-d.y/length,d.x/length);
            const float wa=(stroke.w0+extra)*unit*.5f,wb=(stroke.w1+extra)*unit*.5f;
            const ImVec2 poly[]={a+n*wa,a-n*wa,b-n*wb,b+n*wb};
            draw->AddConvexPolyFilled(poly,4,Comic::Detail::Color(color));
        }
    };
    layer(6,ImVec2(2,3)*unit,lite_colors::Ink);
    layer(4,ImVec2(0,0),lite_colors::Ink);
    layer(0,ImVec2(0,0),lite_colors::Section);
    Slash(draw,origin+ImVec2(1,44)*unit,origin+ImVec2(-4,46)*unit,3*unit,lite_colors::Section);
    Slash(draw,origin+ImVec2(139,40)*unit,origin+ImVec2(148,37)*unit,3*unit,lite_colors::Section);
}
inline void TabPlate(ImDrawList* draw,ImRect rect,bool active,bool hot,bool held,float s) {
    const auto fill=active?lite_colors::Accent:lite_colors::Section;
    Comic::Detail::HeaderSlanted(draw,rect,Comic::Detail::Darken(fill,held?.2f:hot&&!active?.1f:0.f));
    if(active){
        const ImVec2 a(rect.Min.x+12*s,rect.Max.y-5*s),b(rect.Min.x+33*s,rect.Max.y-1*s),c(rect.Min.x+2*s,rect.Max.y+10*s);
        draw->AddTriangleFilled(a,b,c,Comic::Detail::Color(lite_colors::Ink));
        draw->AddTriangleFilled(a+ImVec2(1,-1)*s,b-ImVec2(6,0)*s,c+ImVec2(4,-5)*s,Comic::Detail::Color(fill));
    }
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
    const ImRect corner({rect.Max.x-190.f*scale,rect.Max.y-154.f*scale},
        {rect.Max.x-14.f*scale,rect.Max.y-14.f*scale});
    Halftone(draw,corner,scale,(lite_colors::Accent & ~IM_COL32_A_MASK) | (95u << IM_COL32_A_SHIFT),false,.95f);
    draw->AddTriangleFilled({rect.Min.x+120.f*scale,rect.Max.y-11.f*scale},
        {rect.Min.x+183.f*scale,rect.Max.y-28.f*scale},{rect.Min.x+165.f*scale,rect.Max.y-11.f*scale},cream);
}
}
