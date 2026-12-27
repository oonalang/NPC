#pragma once
#include "../ImGui/imgui.h"
#include "HorizonArt.h"
#include <algorithm>
#include <cmath>

namespace shai_lite {
inline constexpr char name[] = "SHAI ULTIMA LITE";
inline constexpr const char* pages[] = {"Quick","Players","Aimbot","Trigger","Memory","Skins","Settings"};
inline constexpr ImU32 accents[] = {IM_COL32(255,89,70,255),IM_COL32(255,187,103,255),
    IM_COL32(192,242,83,255),IM_COL32(158,188,252,255),IM_COL32(201,182,255,255)};
inline constexpr const char* colors[] = {"Vermilion","Honey","Lime","Sky","Iris"};
inline constexpr ImU32 paper=IM_COL32(247,245,239,255), ink=IM_COL32(24,25,28,255),
    muted=IM_COL32(185,185,188,255), tile=IM_COL32(37,38,42,255),
    rule=IM_COL32(56,57,60,255), dock=IM_COL32(16,17,20,255);

struct Artwork {
    ImFontAtlas* owner=nullptr;
    int slot=-1;
    ImVec2 uv{}, pixel{};
    bool ready=false;
    bool reserve(ImFontAtlas& atlas) {
        if (atlas.Locked) return false;
        *this={};
        owner=&atlas;
        atlas.TexDesiredWidth=std::max(atlas.TexDesiredWidth,1024);
        slot=atlas.AddCustomRectRegular(898,298);
        return slot>=0;
    }
    bool paint(ImFontAtlas& atlas) {
        ready=false;
        if (owner!=&atlas || atlas.Locked || slot<0 || slot>=atlas.CustomRects.Size || !atlas.IsBuilt()) return false;
        auto* rect=atlas.GetCustomRectByIndex(slot);
        if (!rect->IsPacked() || rect->Width!=898 || rect->Height!=298) return false;
        unsigned char* data=nullptr;
        int width=0,height=0;
        atlas.GetTexDataAsRGBA32(&data,&width,&height);
        if (!data || width<rect->X+898 || height<rect->Y+298) return false;
        auto* dst=reinterpret_cast<ImU32*>(data);
        int n=0;
        for (size_t j=0;j<sizeof(atlasRuns);j+=2) {
            int id=atlasRuns[j+1], count=atlasRuns[j];
            if (n+count>896*296 || (id>int(sizeof(shades)) && (id<32 || id>47))) return false;
            int v=id>=32?255:id?shades[id-1]:0;
            ImU32 col=id>=32?IM_COL32(255,255,255,(id-32)*17):
                id?IM_COL32(v,v+1,v+3,255):0;
            while (count-->0) {
                dst[(rect->Y+1+n/896)*width+rect->X+1+n%896]=col;
                ++n;
            }
        }
        pixel={1.f/width,1.f/height};
        uv={(rect->X+1)*pixel.x,(rect->Y+1)*pixel.y};
        return ready=n==896*296;
    }
};
struct Canvas {
    ImDrawList* draw;
    const Artwork& art;
    ImFont* body;
    ImFont* bold;
    ImVec2 origin;
    float s;
    ImVec2 pt(float x,float y) const {return {origin.x+x*s,origin.y+y*s};}
    void box(float x,float y,float w,float h,ImU32 col,float round=0) const {
        draw->AddRectFilled(pt(x,y),pt(x+w,y+h),col,round*s);
    }
    void dot(float x,float y,float radius,ImU32 col) const {
        draw->AddCircleFilled(pt(x,y),radius*s,col);
    }
    void label(float x,float y,const char* str,float size,ImU32 col=paper,float align=0,bool strong=true) const {
        auto* f=strong?bold:body;
        float fs=size*s;
        auto a=pt(x,y);
        a.x-=align*f->CalcTextSizeA(fs,10000,0,str).x;
        a.y-=fs*.5f;
        draw->AddText(f,fs,a,col,str);
    }
    bool tap(int id,float x,float y,float w,float h) const {
        ImGui::SetCursorScreenPos(pt(x,y));
        ImGui::PushID(id);
        bool pressed=ImGui::InvisibleButton("##hit",{w*s,h*s});
        ImGui::PopID();
        return pressed;
    }
    void sprite(float x,float y,float w,float h,float u,float v,float sw,float sh,ImU32 tint) const {
        if (!art.ready || art.owner!=ImGui::GetIO().Fonts) return;
        auto a=art.uv,b=art.pixel;
        draw->AddImage(art.owner->TexID,pt(x,y),pt(x+w,y+h),
            {a.x+u*b.x,a.y+v*b.y},{a.x+(u+sw)*b.x,a.y+(v+sh)*b.y},tint);
    }
    void logo(float x,float y,float w,ImU32 col) const {
        sprite(x-w/2,y-w*.36f,w,w*.72f,644,241,60,43,col);
    }
    void icon(int id,float x,float y,float size,ImU32 col) const {
        sprite(x-size/2,y-size/2,size,size,64*id+4,235,56,56,col);
    }
    void toggle(float x,float y,bool on,ImU32 accent) const {
        box(x-58,y-16,58,32,on?accent:IM_COL32(73,74,78,255),16);
        dot(x-(on?16:42),y,11.5f,on?ink:paper);
    }
};
inline Artwork artwork;
}

