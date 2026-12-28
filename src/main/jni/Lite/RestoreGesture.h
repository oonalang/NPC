#pragma once
#include <cmath>
#include <algorithm>
namespace lite_restore {
class DoubleTap {
    bool down=false,armed=false,moved=false;
    int finger=0;
    double pressedAt=0,lastTap=-1,previous=-1;
    float startX=0,startY=0,firstX=0,firstY=0,lastX=0,lastY=0,screenW=0,screenH=0;
public:
    void Reset() { *this={}; }
    bool Update(bool hidden,int count,int id,float x,float y,bool released,bool canceled,
        double now,float width,float height) {
        if(!hidden || count>1 || canceled || !std::isfinite(now) || width<=0 || height<=0) {
            Reset();return false;
        }
        if((previous>=0 && now<previous) || width!=screenW || height!=screenH)Reset();
        screenW=width;screenH=height;previous=now;
        if(armed && now-lastTap>.32)armed=false;
        const float slop=std::max(12.f,std::min(width,height)*.025f);
        const float proximity=slop*2.f;
        if(count>0) {
            if(!std::isfinite(x)||!std::isfinite(y)){Reset();return false;}
            if(!down) {
                if(released)return false;
                down=true;finger=id;pressedAt=now;startX=x;startY=y;moved=false;
            }
            if(id!=finger){Reset();return false;}
            lastX=x;lastY=y;
            const float dx=x-startX,dy=y-startY;
            moved=moved || dx*dx+dy*dy>slop*slop;
        }
        if(down && (count<=0 || released)) {
            down=false;
            if(moved || now-pressedAt>.22){armed=false;return false;}
            const float dx=lastX-firstX,dy=lastY-firstY;
            if(armed && now-lastTap<=.32 && dx*dx+dy*dy<=proximity*proximity) {
                Reset();return true;
            }
            armed=true;lastTap=now;firstX=lastX;firstY=lastY;
        }
        return false;
    }
};
}
