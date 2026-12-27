#pragma once
#include "Ultima.h"
#include "UltimaMotion.h"
namespace lite_ultima {
inline constexpr int kNavigationSlots=7;
struct Canvas {
    ImRect bounds;
    float scale;
    bool compact;
    ImVec2 At(float x,float y) const {return bounds.Min+ImVec2(x,y)*scale;}
    float WorkLeft() const {return At(24,0).x;}
    float WorkRight() const {return At(872,0).x;}
    float FooterY() const {return At(0,495).y;}
    ImRect Minimize() const {return {At(800,0),At(896,75)};}
};
}

