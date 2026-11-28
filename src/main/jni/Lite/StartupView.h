#pragma once
#include "Widgets.h"
#include "StartupMotion.h"

namespace lite_startup {
inline constexpr float pi = 3.14159265358979323846f;
inline ImU32 Ink(int gray, float alpha = 1.f) {
    return IM_COL32(gray,gray,gray,int(255.f*ImClamp(alpha*ImGui::GetStyle().Alpha,0.f,1.f)));
}
inline void Centered(ImFont* font, float size, ImVec2 center, const char* text, ImU32 color) {
    if (!font) font = ImGui::GetFont();
    const auto measured = font->CalcTextSizeA(size,FLT_MAX,0,text);
    ImGui::GetWindowDrawList()->AddText(font,size,{center.x-measured.x*.5f,center.y},color,text);
}
inline ImVec2 Rotate(ImVec2 point, ImVec2 center, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    const auto local = point - center;
    return center + ImVec2(local.x * c - local.y * s, local.x * s + local.y * c);
}
inline void Panel(ImDrawList* draw, ImVec2 center, ImVec2 size, float angle, ImU32 fill, ImU32 border, float width = 2.f) {
    const auto half = size * .5f;
    const ImVec2 corners[4]{center + ImVec2(-half.x, -half.y), center + ImVec2(half.x, -half.y),
        center + ImVec2(half.x, half.y), center + ImVec2(-half.x, half.y)};
    ImVec2 points[4];
    for (int index = 0; index < 4; ++index) points[index] = Rotate(corners[index], center, angle);
    draw->AddQuadFilled(points[0], points[1], points[2], points[3], fill);
    draw->AddPolyline(points, 4, border, ImDrawFlags_Closed, width);
}
inline void Sparkle(ImDrawList* draw, ImVec2 center, float radius, ImU32 color) {
    const float inner = radius * .22f;
    const ImVec2 points[8]{center + ImVec2(0, -radius), center + ImVec2(inner, -inner),
        center + ImVec2(radius, 0), center + ImVec2(inner, inner), center + ImVec2(0, radius),
        center + ImVec2(-inner, inner), center + ImVec2(-radius, 0), center + ImVec2(-inner, -inner)};
    draw->AddConvexPolyFilled(points, 8, color);
}
inline void Brush(ImDrawList* draw, ImVec2 center, float scale, float angle, ImU32 color) {
    if (sakuga_art::rectIds[0] < 0 || sakuga_art::uv1[0].x <= 0.f) return;
    const ImVec2 half(sakuga_art::donWidth * scale * .5f, sakuga_art::donHeight * scale * .5f);
    const ImVec2 corners[4]{center + ImVec2(-half.x, -half.y), center + ImVec2(half.x, -half.y),
        center + ImVec2(half.x, half.y), center + ImVec2(-half.x, half.y)};
    ImVec2 points[4];
    for (int index = 0; index < 4; ++index) points[index] = Rotate(corners[index], center, angle);
    draw->AddImageQuad(ImGui::GetIO().Fonts->TexID, points[0], points[1], points[2], points[3],
        sakuga_art::uv0[0], {sakuga_art::uv1[0].x, sakuga_art::uv0[0].y},
        sakuga_art::uv1[0], {sakuga_art::uv0[0].x, sakuga_art::uv1[0].y}, color);
}
inline void Card(bool reducedMotion) {
    auto* window=ImGui::GetCurrentWindow(); auto* draw=window->DrawList;
    const auto pos=window->Pos,size=window->Size;
    const float alpha=ImGui::GetStyle().Alpha;
    draw->PushClipRect(pos,pos+size,false);
    draw->AddRectFilled(pos,pos+size,yhana_vfx::Fade(IM_COL32(25,20,36,255),alpha),18);
    draw->AddRect(pos+ImVec2(.5f,.5f),pos+size-ImVec2(.5f,.5f),yhana_vfx::Fade(yhana_vfx::Shadow,alpha),18,0,1.5f);
    const auto c=pos+ImVec2(size.x-48.f,52.f);
    yhana_vfx::Ribbon(draw,c,-.65f,55.f,9.f,alpha*.85f,0x5948u);
    yhana_vfx::Monogram(draw,c,13.f,alpha);
    draw->PopClipRect();
    (void)reducedMotion;
}
inline void Header(ImFont* titleFont, bool pending) {
    if (!titleFont) titleFont = ImGui::GetFont();
    const auto pos = ImGui::GetWindowPos();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddText(titleFont, 27, pos + ImVec2(25, 21), Ink(242), "YHANA");
    draw->AddText(ImGui::GetFont(), 12, pos + ImVec2(27, 62), Ink(150),
        pending ? "Checking your access" : "Sign in to continue");
}
inline bool Secondary(const char* label, ImVec2 size) {
    const auto lo = ImGui::GetCursorScreenPos();
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton(label,size));
    const bool held = ImGui::IsItemActive(), hovered = ImGui::IsItemHovered();
    const auto shift = held ? ImVec2(1, 2) : ImVec2(0, 0);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(lo + ImVec2(3, 4), lo + size + ImVec2(3, 4), IM_COL32(9, 7, 15, 235), 10);
    draw->AddRectFilled(lo + shift, lo + size + shift,
        lite_widgets::Fade(hovered ? lite_colors::BindItemBg : lite_colors::Card), 10);
    draw->AddRect(lo + shift, lo + size + shift,
        lite_widgets::Fade(hovered ? lite_colors::Accent : lite_colors::CardBorder), 10, 0, 1.8f);
    Centered(nullptr, 13, {lo.x + size.x * .5f + shift.x, lo.y + (size.y - 13.f) * .5f + shift.y}, label, Ink(225));
    return pressed;
}
inline bool Primary(const char* label, bool pending, bool reduced, ImVec2 size) {
    const auto lo = ImGui::GetCursorScreenPos();
    const bool pressed = lite_widgets::Tap(ImGui::InvisibleButton("Authenticate",size));
    const bool held = ImGui::IsItemActive(), hovered = ImGui::IsItemHovered();
    const auto shift = held ? ImVec2(2, 2) : ImVec2(0, 0);
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(lo + ImVec2(5, 5), lo + size + ImVec2(5, 5), IM_COL32(9, 7, 15, 245), 12);
    draw->AddRectFilled(lo + shift, lo + size + shift,
        lite_widgets::Fade(hovered ? lite_colors::AccentHover : lite_colors::Accent), 12);
    draw->AddRect(lo + shift, lo + size + shift, IM_COL32(19, 15, 27, 255), 12, 0, 2.2f);
    const auto center = lo + size * .5f + shift;
    if (pending) {
        const float time = reduced ? 0.f : float(ImGui::GetTime());
        const float a=ImGui::GetStyle().Alpha;
        const float step=yhana_vfx::Cel(time);
        for(int i=0;i<3;++i) {
            const float angle=i*2.f*pi/3.f+step*3.f;
            yhana_vfx::Bolt(draw,center+yhana_vfx::Axis(angle)*13.f,angle+pi,10.f,1.6f,a,0x332u+i);
        }
        yhana_vfx::Monogram(draw,center,7.f,a);
    } else {
        Centered(nullptr, 15, {center.x, center.y - 7.5f}, label, lite_colors::AccentInk);
        Sparkle(draw, lo + size - ImVec2(19, size.y * .5f) + shift, 6.5f, lite_colors::AccentInk);
    }
    return pressed;
}
inline void Arc(ImDrawList* draw, ImVec2 center, float radius, float angle, float length, ImU32 color, float width) {
    draw->PathArcTo(center,radius,angle,angle+length,24);
    draw->PathStroke(color,0,width);
}
inline void Mark(ImVec2 center,const Frame& frame) {
    auto* draw=ImGui::GetWindowDrawList();
    const float alpha=ImGui::GetStyle().Alpha;
    const float t=frame.reducedMotion?0.f:yhana_vfx::Cel(float(frame.elapsed));
    const float finish=ImClamp(frame.finish,0.f,1.f);
    if(finish<=0.f) {
        for(int i=0;i<5;++i) {
            const float a=t*1.6f+i*2.f*pi/5.f;
            const auto axis=yhana_vfx::Axis(a);
            yhana_vfx::Wisp(draw,center+axis*29.f,a+pi*.70f,35.f,7.f,alpha*.9f,0x5948u+i);
            if(!frame.reducedMotion) yhana_vfx::Bolt(draw,center+axis*22.f,a,16.f,1.6f,alpha*.8f,0x92u+i+uint32_t(t*12.f));
        }
        yhana_vfx::Monogram(draw,center,19.f,alpha);
    } else {
        const float k=frame.reducedMotion?1.f:yhana_vfx::Cel(finish*float(finishSeconds))/float(finishSeconds);
        if(!frame.reducedMotion) {
            const float fade=alpha*(1.f-ImClamp(k,0.f,1.f));
            for(int i=0;i<7;++i) {
                const float a=i*2.f*pi/7.f;
                yhana_vfx::Bolt(draw,center+yhana_vfx::Axis(a)*(12.f+32.f*k),a,26.f*(1.f-.4f*k),2.f,fade,0x7831u+i);
            }
            yhana_vfx::Ribbon(draw,center,-.65f,96.f*(.3f+.7f*yhana_vfx::Out(k*3.f)),12.f*(1.f-.8f*k),fade,0x873u);
        }
        const ImVec2 pts[]={center+ImVec2(-11,0),center+ImVec2(-3,8),center+ImVec2(14,-11)};
        draw->AddPolyline(pts,3,yhana_vfx::Fade(yhana_vfx::Flash,alpha*Ease(finish)),0,3.f);
    }
}
inline void Loading(ImFont* titleFont, float progress, const Frame& frame) {
    const auto pos = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
    const auto center = pos+size*.5f;
    Mark({center.x,center.y-57.f},frame);
    Centered(titleFont,24,{center.x,center.y+1.f},"YHANA",Ink(242));
    Centered(nullptr,13,{center.x,center.y+38.f},frame.finish>0?"You're all set":"Preparing your interface",Ink(145));
    auto* draw = ImGui::GetWindowDrawList();
    const float width = ImMin(168.f,size.x-64.f);
    const ImVec2 lo(center.x-width*.5f,center.y+94.f), hi=lo+ImVec2(width,7.f);
    draw->AddRectFilled(lo+ImVec2(3,4),hi+ImVec2(3,4),IM_COL32(9, 7, 15, 235),5);
    draw->AddRectFilled(lo,hi,Ink(32),5);
    draw->AddRect(lo,hi,Ink(150),5,0,1.4f);
    progress=ImClamp(progress,0.f,1.f);
    const float amount = progress;
    if (amount>0) draw->AddRectFilled(lo,{lo.x+width*ImClamp(amount,0.f,1.f),hi.y},lite_widgets::Fade(lite_colors::Accent),5);
}
}
