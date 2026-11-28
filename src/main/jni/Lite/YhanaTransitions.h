#pragma once
#include "YhanaVfx.h"
#include <string>


namespace yhana_transition {
struct Motion {
    bool initialized=false, visible=false, running=false;
    double start=0.;
    ImRect bounds{};
    void Update(double now,bool ready,bool show,bool reduced,ImRect rect) {
        if(!ready) { *this={}; return; }
        if(!initialized) { initialized=true; visible=show; bounds=rect; return; }
        if(show!=visible) { visible=show; running=!reduced; start=now; }
        if(show) bounds=rect;
        if(reduced || now<start || now-start>=Duration()) running=false;
    }
    float Duration() const { return visible?.26f:.22f; }
    float Progress(double now) const { return running?yhana_vfx::Clamp(float((now-start)/Duration())):1.f; }
    float Alpha(double now) const { return visible?yhana_vfx::Out(Progress(now)):0.f; }
    void Draw(ImDrawList* d,double now,float scale) const {
        if(!running || scale<=0.f) return;
        const float p=Progress(now), t=yhana_vfx::Clamp(yhana_vfx::Cel(p*Duration())/Duration());
        const float a=1.f-p;
        const ImVec2 size=bounds.GetSize(), mid=bounds.GetCenter();
        if(size.x<=0.f || size.y<=0.f) return;
        d->PushClipRect(bounds.Min,bounds.Max,true);
        if(visible) {
            const float x=ImLerp(bounds.Min.x,bounds.Max.x,t);
            const float width=ImMin(size.x*.12f,34.f*scale)*(1.f-.45f*t);
            yhana_vfx::Ribbon(d,{x,mid.y},-1.32f,size.y*1.45f,width,a*.86f,43u);
            for(int i=0;i<3;++i) yhana_vfx::Bolt(d,{x, bounds.Min.y+size.y*(.22f+i*.28f)},3.05f-i*.18f,ImMin(size.x*.19f,90.f*scale)*a,1.8f*scale,a,77u+i);
        } else {
            const float inset=size.x*.42f*yhana_vfx::Out(t);
            const ImVec2 lo=bounds.Min+ImVec2(inset,size.y*.34f*t), hi=bounds.Max-ImVec2(inset,size.y*.34f*t);
            d->AddRectFilled(lo,hi,yhana_vfx::Fade(yhana_vfx::Shadow,a*.26f),10.f*scale);
            d->AddRect(lo,hi,yhana_vfx::Fade(yhana_vfx::Edge,a*.65f),10.f*scale,0,1.4f*scale);
            for(int i=0;i<5;++i) {
                const float x=ImLerp(lo.x,hi.x,(i+.5f)/5.f);
                yhana_vfx::Wisp(d,{x,hi.y},-1.57f+(i-2)*.24f,(24.f+38.f*t)*scale,(8.f+5.f*t)*scale,a*.8f,193u+i);
            }
        }
        d->PopClipRect();
    }
};
struct Notice {
    std::string last;
    double born=0.;
    bool active=false;
    void Update(double now,bool show,const char* message) {
        const char* value=message?message:"";
        if(!show) { active=false; last=value; return; }
        if(last!=value) { last=value; active=!last.empty(); born=now; }
        if(now<born || now-born>=3.0) active=false;
    }
    void Draw(ImDrawList* d,double now,ImRect bounds,float scale,bool reduced) const {
        if(!active || scale<=0.f) return;
        const float age=float(now-born);
        const float alpha=reduced?1.f:ImMin(yhana_vfx::Out(age/.18f),yhana_vfx::Out((3.f-age)/.22f));
        const float w=ImMin(290.f*scale,bounds.GetWidth()-20.f*scale), h=56.f*scale;
        if(w<70.f*scale || bounds.GetHeight()<h+12.f*scale) return;
        const ImVec2 lo(bounds.Max.x-w-10.f*scale,bounds.Min.y+8.f*scale-(reduced?0.f:10.f*scale*(1.f-alpha))), hi=lo+ImVec2(w,h);
        d->PushClipRect(bounds.Min,bounds.Max,true);
        d->AddRectFilled(lo,hi,yhana_vfx::Fade(yhana_vfx::Ink,alpha*.96f),8.f*scale);
        d->AddRect(lo,hi,yhana_vfx::Fade(yhana_vfx::Violet,alpha*.8f),8.f*scale);
        d->AddRectFilled(lo+ImVec2(5,8)*scale,{lo.x+8.f*scale,hi.y-8.f*scale},yhana_vfx::Fade(yhana_vfx::Edge,alpha),2.f*scale);
        const ImVec2 text=lo+ImVec2(15,5)*scale;
        const auto* font=ImGui::GetFont();
        d->AddText(font,11.f*scale,text,yhana_vfx::Fade(yhana_vfx::Edge,alpha),"YHANA / NOTICE");
        const ImVec4 clip(lo.x+15.f*scale,lo.y+20.f*scale,hi.x-7.f*scale,hi.y-5.f*scale);
        d->AddText(font,12.f*scale,lo+ImVec2(15,20)*scale,yhana_vfx::Fade(yhana_vfx::Flash,alpha),last.c_str(),nullptr,w-24.f*scale,&clip);
        if(!reduced && age<.28f) {
            const float t=yhana_vfx::Clamp(yhana_vfx::Cel(age)/.28f);
            yhana_vfx::Wisp(d,lo+ImVec2(12,8)*scale,-.45f,(16.f+25.f*t)*scale,6.f*scale,alpha*(1.f-t),401u);
        }
        d->PopClipRect();
    }
};
}
