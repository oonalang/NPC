#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <sys/stat.h>
struct Vector2 {float x,y;};
struct Vector3 {float x,y,z;};
#include "../src/main/jni/System/Core/SaveConfig.h"
float menu[4]{.6f,.4f,.9f,1.f};
bool isJumpAdjustmentEnabled=false,SnowB=false,isSpeedHackEnabled=false;
float jumpHeightMultiplier=1.f,SnowBsize=0.f,speedHackMultiplier=1.f;

int main(int argc,char** argv) {
    assert(argc==2);androidFilesDir=std::string(argv[1])+"/";
    auto settings=PhantomTrigger::GetSettings();settings.showDot=true;settings.enabled=false;
    PhantomTrigger::SetSettings(settings);
    auto& style=TriggerDotStyle::appearance;style={};
    style.shape=TriggerDotStyle::Shape::CircleCross;style.radius=19;style.gap=7;style.thickness=4;
    style.offsetX=17;style.offsetY=-13;style.centerDot=true;style.centerDotRadius=3;
    style.opacity=.6f;style.outline=2;style.color[0]=.2f;style.color[1]=.8f;style.color[2]=.4f;
    style.outlineColor[0]=.3f;style.outlineColor[1]=.2f;style.outlineColor[2]=.1f;
    SaveConfiguration("crosshair");style={};settings.showDot=false;PhantomTrigger::SetSettings(settings);
    assert(LoadConfiguration("crosshair"));
    assert(style.shape==TriggerDotStyle::Shape::CircleCross && style.radius==19 && style.gap==7 && style.thickness==4);
    assert(style.offsetX==17 && style.offsetY==-13 && style.centerDot && style.centerDotRadius==3);
    assert(style.opacity==.6f && style.outline==2 && style.color[0]==.2f && style.outlineColor[0]==.3f);
    assert(PhantomTrigger::GetSettings().showDot && !PhantomTrigger::GetSettings().enabled);
    nlohmann::json stored;{std::ifstream input(androidFilesDir+"configs/crosshair.json");input>>stored;}
    const auto write=[&] {std::ofstream output(androidFilesDir+"configs/legacy.json");output<<stored;};
    stored["TriggerDot"]={{"Radius",8},{"Outline",2},{"Opacity",.7},{"Red",.1},{"Green",.2},{"Blue",.3}};
    write();assert(LoadConfiguration("legacy"));
    assert(style.shape==TriggerDotStyle::Shape::Dot && style.radius==8 && style.outline==2 && style.opacity==.7f);
    assert(style.gap==3 && style.thickness==2 && style.offsetX==0 && !style.centerDot && style.outlineColor[0]==0);
    assert(PhantomTrigger::GetSettings().showDot && !PhantomTrigger::GetSettings().enabled);
    stored["TriggerDot"]={{"Enabled",false},{"Shape",4},{"Gap",999},{"Radius",99},{"Thickness",99},{"OffsetX",10000},{"CenterDotRadius",99}};
    write();assert(LoadConfiguration("legacy"));
    assert(style.shape==TriggerDotStyle::Shape::TShape && style.radius==32 && style.gap==24 && style.thickness==8);
    assert(style.offsetX==100 && style.centerDotRadius==8 && !PhantomTrigger::GetSettings().showDot);
    stored["TriggerDot"]={{"Shape",999999999999ULL},{"Radius","bad"},{"Gap",nullptr},{"CenterDot","yes"},{"Enabled","yes"}};
    write();assert(LoadConfiguration("legacy"));
    assert(style.shape==TriggerDotStyle::Shape::Dot && style.radius==3 && !style.centerDot && !PhantomTrigger::GetSettings().showDot);
    std::puts("Crosshair config: full settings and enable state round trip, legacy dot compatibility, bounds, malformed fields and independent trigger enable passed");
}
