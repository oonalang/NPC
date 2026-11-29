#pragma once
#include "Colors.h"
#include "ComicWidgets.h"
#include "ComicAssets.h"

namespace lite_comic {
inline void Frame(ImDrawList* draw, ImRect rect, ImU32 fill, float scale) {
    using namespace Comic::Detail;
    const float cut = comic_tokens::cut * scale;
    Polygon(draw, rect, lite_colors::Ink, cut);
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
        const float radius = (.45f + (reverse ? 1.f-strength : strength)*2.8f)*scale;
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
inline void Slash(ImDrawList* draw,ImVec2 a,ImVec2 b,float w,ImU32 color) {
    const auto d=b-a;const float length=std::sqrt(d.x*d.x+d.y*d.y);
    if(length<.01f)return;
    const ImVec2 n(-d.y/length,d.x/length);
    const ImVec2 points[]={a+n*w*.5f,a+d*.12f-n*w*.5f,b-n*w*.08f,b+n*w*.05f};
    draw->AddConvexPolyFilled(points,4,Comic::Detail::Color(color));
}
inline void OutlinedTitle(ImDrawList* draw,ImRect rect,const char* text,float size,ImU32 color,float w) {
    const ImVec2 offsets[]={{-w,0},{w,0},{0,-w},{0,w},{w,w}};
    for(const auto& o:offsets)Title(draw,Comic::Detail::Shift(rect,o.x,o.y),text,size,lite_colors::Ink);
    Title(draw,rect,text,size,color);
}
inline void BrushBrand(ImDrawList* draw,ImRect bounds,float scale) {
    // Original hand-shaped SHAI lettering: angular brush strokes with overlapping ink joins.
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
    // Tapered bristle flecks remain attached to the letterform, not scattered.
    Slash(draw,origin+ImVec2(1,44)*unit,origin+ImVec2(-4,46)*unit,3*unit,lite_colors::Section);
    Slash(draw,origin+ImVec2(139,40)*unit,origin+ImVec2(148,37)*unit,3*unit,lite_colors::Section);
}
inline void TabPlate(ImDrawList* draw,ImRect rect,bool active,bool hot,bool held,float s) {
    const auto fill=active?lite_colors::Accent:lite_colors::Section;
    Comic::Detail::Slanted(draw,rect,Comic::Detail::Darken(fill,held?.2f:hot&&!active?.1f:0.f));
    if(active){
        const ImVec2 a(rect.Min.x+12*s,rect.Max.y-5*s),b(rect.Min.x+33*s,rect.Max.y-1*s),c(rect.Min.x+2*s,rect.Max.y+10*s);
        draw->AddTriangleFilled(a,b,c,Comic::Detail::Color(lite_colors::Ink));
        draw->AddTriangleFilled(a+ImVec2(1,-1)*s,b-ImVec2(6,0)*s,c+ImVec2(4,-5)*s,Comic::Detail::Color(fill));
    }
}
inline void RailPlate(ImDrawList* draw,ImRect rect,bool active,bool hot,bool held,float s) {
    const auto fill=active?lite_colors::Accent:hot?lite_colors::DropdownGradTop:lite_colors::Card;
    Comic::Detail::Frame(draw,rect,Comic::Detail::Darken(fill,held?.22f:0.f),
        active?lite_colors::Section:hot?lite_colors::Accent:IM_COL32(119,119,128,255),6);
}
inline void RailIcon(ImDrawList* draw,int index,ImVec2 center,float s) {
    const auto p=[&](float x,float y){return center+ImVec2(x,y)*s;};
    const float w=2.3f*s;const ImU32 c=Comic::Detail::Color(lite_colors::Section);
    const auto line=[&](float x,float y,float a,float b){draw->AddLine(p(x,y),p(a,b),c,w);};
    switch(index){
    case 0:{const ImVec2 a[]={p(-12,-1),p(0,-12),p(12,-1),p(9,-1),p(9,11),p(2,11),p(2,3),p(-2,3),p(-2,11),p(-9,11),p(-9,-1)};draw->AddPolyline(a,IM_ARRAYSIZE(a),c,ImDrawFlags_Closed,w);break;}
    case 1:draw->AddCircle(p(-4,-6),4.5f*s,c,16,w);draw->AddCircle(p(8,-5),3.5f*s,c,16,w);
        draw->AddRect(p(-12,2),p(3,10),c,2*s,0,w);draw->AddRect(p(5,2),p(12,10),c,s,0,w);break;
    case 2:draw->AddCircle(center,9*s,c,24,w);draw->AddCircleFilled(center,2.4f*s,c,12);line(0,-13,0,-6);line(0,6,0,13);line(-13,0,-6,0);line(6,0,13,0);break;
    case 3:{const ImVec2 a[]={p(2,-13),p(-9,2),p(-1,2),p(-4,13),p(10,-3),p(2,-3)};draw->AddPolyline(a,6,c,ImDrawFlags_Closed,w);break;}
    case 4:draw->AddCircle(center,8.5f*s,c,24,w);draw->AddCircle(center,3.2f*s,c,16,w);
        for(int i=0;i<8;++i){const float a=i*IM_PI*.25f;const ImVec2 d(std::cos(a),std::sin(a));draw->AddLine(center+d*8.f*s,center+d*12.f*s,c,3*s);}break;
    case 5:{const ImVec2 a[]={p(-4,2),p(8,-11),p(12,-8),p(0,6)};draw->AddPolyline(a,4,c,ImDrawFlags_Closed,w);
        const ImVec2 b[]={p(-4,2),p(-8,4),p(-12,11),p(-4,10),p(0,6)};draw->AddPolyline(b,5,c,ImDrawFlags_Closed,w);break;}
    default:{const ImVec2 a[]={p(-12,-8),p(-3,-8),p(0,-4),p(12,-4),p(12,10),p(-12,10)};draw->AddPolyline(a,6,c,ImDrawFlags_Closed,w);break;}
    }
}
inline void ShellDecoration(ImDrawList* draw, ImRect rect, float scale) {
    const float y=rect.Min.y+comic_tokens::tabBand*scale;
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
    // Keep the art within the bottom frame band, outside scrolling content.
    const ImRect band({rect.Min.x+17.f*scale,rect.Max.y-16.f*scale},rect.Max-ImVec2(17,12)*scale);
    if(band.GetWidth()>0&&band.GetHeight()>0){
        draw->PushClipRect(band.Min,band.Max,true);
        Slash(draw,band.Max,{band.Max.x-170.f*scale,band.Min.y},8.f*scale,lite_colors::Accent);
        Slash(draw,band.Max-ImVec2(12,0)*scale,{band.Max.x-105.f*scale,band.Min.y},4.f*scale,lite_colors::Section);
        draw->PopClipRect();
    }
    const float edge=ImMin(115.f*scale,rect.GetWidth()*.23f);
    Halftone(draw,{rect.Min+ImVec2(13,12)*scale,{rect.Min.x+edge,y-5.f*scale}},scale,lite_colors::Accent,true);
    Slash(draw,{rect.Max.x-14.f*scale,rect.Min.y+12.f*scale},{rect.Max.x-195.f*scale,y-9.f*scale},8.f*scale,lite_colors::Ink);
}
}
