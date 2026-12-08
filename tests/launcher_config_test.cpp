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
    Config.Aim.LauncherTracking=true;Config.Aim.LauncherTargets=2;Config.Aim.LauncherFov=275;
    Config.Aim.AimSilent=true;Config.Aim.Cross=45;
    SaveConfiguration("launcher");Config.Aim.LauncherTracking=false;Config.Aim.LauncherTargets=0;Config.Aim.LauncherFov=120;
    assert(LoadConfiguration("launcher"));
    assert(Config.Aim.LauncherTracking && Config.Aim.LauncherTargets==2 && Config.Aim.LauncherFov==275);
    assert(Config.Aim.AimSilent && Config.Aim.Cross==45);
    assert(launcher_tracking::Read().enabled && launcher_tracking::Read().targets==launcher_tracking::Targets::Both);
    assert(launcher_tracking::Read().fov==275);
    nlohmann::json stored;
    {std::ifstream file(androidFilesDir+"configs/launcher.json");file>>stored;}
    const auto write=[&] {std::ofstream file(androidFilesDir+"configs/old.json");file<<stored;};
    stored.erase("AutoTrack");write();assert(LoadConfiguration("old"));
    assert(!Config.Aim.LauncherTracking && Config.Aim.LauncherTargets==0 && Config.Aim.LauncherFov==120);
    assert(!launcher_tracking::Read().enabled);
    stored["AutoTrack"]={{"Enabled",true},{"Targets",999999999999ULL},{"Fov",99999}};
    write();assert(LoadConfiguration("old"));
    assert(Config.Aim.LauncherTracking && Config.Aim.LauncherTargets==0 && Config.Aim.LauncherFov==500);
    stored["AutoTrack"]["Targets"]=-1;stored["AutoTrack"]["Fov"]=-10;
    write();assert(LoadConfiguration("old"));assert(Config.Aim.LauncherTargets==0 && Config.Aim.LauncherFov==0);
    stored["AutoTrack"]={{"Enabled","yes"},{"Targets","both"},{"Fov","wide"}};
    write();assert(LoadConfiguration("old"));
    assert(!Config.Aim.LauncherTracking && Config.Aim.LauncherTargets==0 && Config.Aim.LauncherFov==120);
    Config.Aim.LauncherTracking=true;Config.Aim.LauncherFov=INFINITY;Config.Aim.LauncherTargets=9;
    SaveConfiguration("invalid");assert(LoadConfiguration("invalid"));
    assert(Config.Aim.LauncherFov==120 && Config.Aim.LauncherTargets==0);
    std::puts("Auto Track configuration: persistence, legacy defaults, malformed values, bounds and independent bullet settings passed");
}
