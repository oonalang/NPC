#pragma once
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../ImGui/imgui_internal.h"
#include <cmath>
#include <cstdint>


namespace yhana_vfx {
inline constexpr ImU32 Ink = IM_COL32(18, 9, 29, 255);
inline constexpr ImU32 Shadow = IM_COL32(63, 26, 106, 255);
inline constexpr ImU32 Violet = IM_COL32(157, 78, 221, 255);
inline constexpr ImU32 Edge = IM_COL32(199, 125, 255, 255);
inline constexpr ImU32 Flash = IM_COL32(244, 232, 255, 255);
inline float Clamp(float t) { return ImClamp(t,0.f,1.f); }
inline float Out(float t) { t=1.f-Clamp(t); return 1.f-t*t*t; }
inline float Cel(float seconds) { return std::floor(ImMax(0.f,seconds)*24.f)/24.f; }
inline ImU32 Fade(ImU32 color,float a) { return (color&0xffffffu)|(uint32_t(255.f*Clamp(a))<<24); }
inline uint32_t Hash(uint32_t x) { x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16); }
inline float Noise(uint32_t seed,int index) { return float(Hash(seed+uint32_t(index)*0x9e3779b9u)&65535u)/65535.f; }
inline ImVec2 Axis(float a) { return {std::cos(a),std::sin(a)}; }
inline void Ribbon(ImDrawList* d,ImVec2 c,float angle,float length,float width,float a,uint32_t seed) {
    if (length<=.2f || width<=.2f || a<=0.f) return;
    const ImVec2 axis=Axis(angle), side=Axis(angle+IM_PI*.5f);
    constexpr int N=8; ImVec2 top[N+1],bottom[N+1],core[N+1];
    for(int i=0;i<=N;++i) {
        const float u=float(i)/N, taper=std::sin(u*IM_PI);
        const float zig=(Noise(seed,i)-.5f)*width*.85f*taper;
        const ImVec2 mid=c+axis*((u-.5f)*length)+side*(zig+width*.65f*std::sin(u*IM_PI));
        top[i]=mid+side*(width*taper*.65f); bottom[i]=mid-side*(width*taper*.35f); core[i]=mid+side*(width*taper*.14f);
    }
    for(int i=0;i<N;++i) {
        d->AddQuadFilled(top[i],top[i+1],bottom[i+1],bottom[i],Fade(Violet,a));
        d->AddQuadFilled(top[i],top[i+1],core[i+1],core[i],Fade(Flash,a));
    }
    d->AddPolyline(top,N+1,Fade(Ink,a),0,ImMax(1.f,width*.12f));
    d->AddPolyline(bottom,N+1,Fade(Ink,a),0,ImMax(1.f,width*.12f));
}
inline void Bolt(ImDrawList* d,ImVec2 origin,float angle,float length,float width,float a,uint32_t seed) {
    if (length<=.2f || width<=.2f || a<=0.f) return;
    const auto axis=Axis(angle), side=Axis(angle+IM_PI*.5f);
    ImVec2 pts[6];
    for(int i=0;i<6;++i) {
        const float u=float(i)/5.f;
        pts[i]=origin+axis*(u*length)+side*((i==0||i==5)?0.f:(Noise(seed,i)-.5f)*length*.32f);
    }
    d->AddPolyline(pts,6,Fade(Ink,a),0,width*2.1f);
    d->AddPolyline(pts,6,Fade(Violet,a),0,width*1.25f);
    d->AddPolyline(pts,6,Fade(Flash,a),0,ImMax(.6f,width*.38f));
}
inline void Wisp(ImDrawList* d,ImVec2 origin,float angle,float length,float width,float a,uint32_t seed) {
    if (length<=.2f || width<=.2f || a<=0.f) return;
    const auto axis=Axis(angle),side=Axis(angle+IM_PI*.5f);
    constexpr int N=12; ImVec2 l[N+1],r[N+1],highlight[N+1];
    for(int i=0;i<=N;++i) {
        const float t=float(i)/N, taper=std::sin(t*IM_PI);
        const float curl=std::sin(t*5.f+Noise(seed,1)*2.f)*width*.75f*taper;
        const float w=width*taper*(.7f+.3f*std::sin(t*14.f+Noise(seed,2)*5.f));
        const auto mid=origin+axis*(t*length)+side*curl;
        l[i]=mid+side*w; r[i]=mid-side*w*.55f; highlight[i]=mid+side*w*.48f;
    }
    for(int i=0;i<N;++i) {
        d->AddQuadFilled(l[i],l[i+1],r[i+1],r[i],Fade(Ink,a));
        d->AddQuadFilled(l[i],l[i+1],highlight[i+1],highlight[i],Fade(Shadow,a));
    }
    d->AddPolyline(l,N+1,Fade(Edge,a*.8f),0,ImMax(.7f,width*.09f));
}
inline void Monogram(ImDrawList* d,ImVec2 c,float r,float a) {
    if(r<=0.f) return;
    const ImVec2 pts[]={c+ImVec2(-r*.68f,-r*.65f),c,c+ImVec2(r*.68f,-r*.65f)};
    d->AddPolyline(pts,3,Fade(Ink,a),0,r*.28f);
    d->AddLine(c,c+ImVec2(0,r*.77f),Fade(Ink,a),r*.28f);
    d->AddPolyline(pts,3,Fade(Flash,a),0,r*.12f);
    d->AddLine(c,c+ImVec2(0,r*.77f),Fade(Flash,a),r*.12f);
}
}
