#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <sys/stat.h>
struct Vector2 { float x,y; };
struct Vector3 { float x,y,z; };
#include "../src/main/jni/System/Core/SaveConfig.h"
float menu[4]{.6f,.4f,.9f,1.f};
bool isJumpAdjustmentEnabled=false,SnowB=false,isSpeedHackEnabled=false;
float jumpHeightMultiplier=1.f,SnowBsize=0.f,speedHackMultiplier=1.f;

int main(int argc,char** argv) {
    assert(argc==2);androidFilesDir=std::string(argv[1])+"/";
    Config.ExtraMenu.Hit=true;Config.ExtraMenu.RedWallhack=true;Config.ExtraMenu.Kinetic=true;
    Config.ESPMenu.Crosshair=true;
    assert(SaveConfiguration("fixed"));
    Config.ExtraMenu.Hit=false;Config.ExtraMenu.RedWallhack=false;Config.ExtraMenu.Kinetic=false;
    Config.ESPMenu.Crosshair=false;
    assert(LoadConfiguration("fixed"));
    assert(Config.ExtraMenu.Hit&&Config.ExtraMenu.RedWallhack&&Config.ExtraMenu.Kinetic&&Config.ESPMenu.Crosshair);
    nlohmann::json stored;
    {std::ifstream file(androidFilesDir+"configs/fixed.json");file>>stored;}
    assert(!stored["FrameRate"].contains("Unlock"));
    for(const char* key:{"HitboxScale","NoSlideFatigue","NoSprintFire","BlueprintTiers"}) {
        assert(!stored["ExtraMenu"].contains(key));
        stored["ExtraMenu"][key]="removed setting";
    }
    stored["ExtraMenu"].erase("RedWallhack");
    stored["ExtraMenu"]["Kinetic"]=false;
    {std::ofstream file(androidFilesDir+"configs/old.json");file<<stored;}
    assert(LoadConfiguration("old"));
    assert(Config.ExtraMenu.Hit&&!Config.ExtraMenu.RedWallhack&&!Config.ExtraMenu.Kinetic);
    assert(SaveConfiguration("migrated"));
    {std::ifstream file(androidFilesDir+"configs/migrated.json");file>>stored;}
    for(const char* key:{"HitboxScale","NoSlideFatigue","NoSprintFire","BlueprintTiers"})
        assert(!stored["ExtraMenu"].contains(key));
    std::puts("Fixed toggles and crosshair round-trip; legacy adjustment/removed-feature keys are ignored and omitted on save");
}
