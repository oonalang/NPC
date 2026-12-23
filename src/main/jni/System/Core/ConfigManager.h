#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H
#include <algorithm>
#include <cstdio>

#include <string>
#include <fstream>
#include <sstream>
#include <jni.h>
#include "FileUtils.h"
#include "Hacks/Hacks.h"
#include "../../BlueprintTierFilter.h"
#include "../../Lite/ProfileVisual.h"
#include "../../Trigger/TriggerDotStyle.h"
#include "../../Trigger/TriggerRuntime.h"
#include "../Hooks/Hitbox.h"
#include "../../Skin/ThrowableConfig.h"

extern JavaVM* VM;

void LoadConfig() {
    std::string textfile = GetFilesDirPath(VM) + "/codmconfig.ini";
    std::ifstream file(textfile.c_str());

    if (!file.is_open()) {
        return;
    }

    throwable_skins::Settings throwables;
    Config.ProfileVisual.winStreakEnabled=false;
    std::snprintf(Config.ProfileVisual.winStreakCount,sizeof(Config.ProfileVisual.winStreakCount),"1");
    Config.ProfileVisual.copyMode=-1;
    Config.ProfileVisual.copyPlayer=0;
    Config.ProfileVisual.copyRank=0;
    Config.ProfileVisual.copyLevel=0;
    Config.ProfileVisual.copyPoints=0;
    Config.ProfileVisual.copyName[0]=0;
    Config.ExtraMenu.CamoTest=false;
    Config.ExtraMenu.CamoTestMode=1;
    bool splitRanks=false, mpEnabled=false, brEnabled=false;
    int overlayMode=0, mpPoints=10000, brPoints=10000;
    std::string line;
    TriggerDotStyle::Appearance loadedCrosshair{};
    bool hasCrosshair=false,hasCrosshairToggle=false,crosshairToggle=false;
    Config.ExtraMenu.HitboxScale = hitbox::defaultScale;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        size_t lastSpace = line.find_last_of(' ');
        if (lastSpace == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, lastSpace);
        std::string valueStr = line.substr(lastSpace + 1);

        if (key == "ESPMenu.isPlayerLine") Config.ESPMenu.isPlayerLine = (valueStr == "1");
        else if (key == "ESPMenu.Box") Config.ESPMenu.Box = (valueStr == "1");
        else if (key == "ESPMenu.Health") Config.ESPMenu.Health = (valueStr == "1");
        else if (key == "ESPMenu.Name") Config.ESPMenu.Name = (valueStr == "1");
        else if (key == "ESPMenu.Distance") Config.ESPMenu.Distance = (valueStr == "1");
        else if (key == "ESPMenu.Count") Config.ESPMenu.Count = (valueStr == "1");
        else if (key == "ESPMenu.Crosshair") Config.ESPMenu.Crosshair = (valueStr == "1");
        else if (key == "ESPMenu.Aimline") Config.ESPMenu.Aimline = (valueStr == "1");
        else if (key == "ESPMenu.Target") Config.ESPMenu.Target = static_cast<LineTarget>(std::stoi(valueStr));
        else if (key == "ESPMenu.BoxType") Config.ESPMenu.BoxType = static_cast<EspBoxType>(std::stoi(valueStr));
        else if (key == "ESPMenu.HealthPosition") Config.ESPMenu.HealthPosition = static_cast<EspHealthPosition>(std::stoi(valueStr));
        else if (key == "ESPMenu.CrosshairType") Config.ESPMenu.CrosshairType = static_cast<CrosshairTarget>(std::stoi(valueStr));
        else if (key == "ESPMenu.EspStyle") Config.ESPMenu.EspStyle = static_cast<EspStyleTarget>(std::stoi(valueStr));
        else if (key == "ESPMenu.WeaponItem") Config.ESPMenu.WeaponItem = (valueStr == "1");
        else if (key == "ESPMenu.WeaponItemDistance") Config.ESPMenu.WeaponItemDistance = std::stof(valueStr);
        else if (key == "ESPMenu.Airdrop") Config.ESPMenu.Airdrop = (valueStr == "1");
        else if (key == "ESPMenu.Arsenal") Config.ESPMenu.Arsenal = (valueStr == "1");
        else if (key == "ESPMenu.Chest") Config.ESPMenu.Chest = (valueStr == "1");
        else if (key == "ESPMenu.HideClosed") Config.ESPMenu.HideClosed = (valueStr == "1");
        else if (key == "Aim.Size" || key == "Aim.size") { Config.Aim.size = std::stof(valueStr); Config.Aim.Cross = Config.Aim.size; }
        else if (key == "Aim.Cross") { Config.Aim.Cross = std::stof(valueStr); Config.Aim.size = Config.Aim.Cross; }
        else if (key == "Aim.AimAssistSize") Config.Aim.AimAssistSize = std::stof(valueStr);
        else if (key == "Aim.Aimbot360") Config.Aim.Aimbot360 = (valueStr == "1");
        else if (key == "Aim.AimSilent") Config.Aim.AimSilent = (valueStr == "1");
        else if (key == "Aim.LauncherPrediction") Config.Aim.LauncherPrediction = (valueStr == "1");
        else if (key == "Aim.JackalSilentAim") Config.Aim.JackalSilentAim = (valueStr == "1");
        else if (key == "Aim.SilentWeaponFilter") {
            const int filter = std::stoi(valueStr);
            Config.Aim.SilentAimWeaponFilter = (filter >= SilentAimAllWeapons && filter <= SilentAimLaunchersOnly)
                ? static_cast<ESilentAimWeapon>(filter) : SilentAimAllWeapons;
        }
        else if (key == "Aim.Target") Config.Aim.Target = static_cast<EAimTarget>(std::stoi(valueStr));
        else if (key == "Aim.Trigger") Config.Aim.Trigger = static_cast<EAimTrigger>(std::stoi(valueStr));
        else if (key == "Aim.By") Config.Aim.By = static_cast<EAim>(std::stoi(valueStr));
        else if (key == "ThrowableSkins.Enabled") throwables.enabled=(valueStr=="1");
        else if (key.compare(0,sizeof("ThrowableSkins.Selection.")-1,"ThrowableSkins.Selection.")==0) {
            std::uint32_t base=0,id=0;
            if(throwable_skins::ParseId(key.substr(sizeof("ThrowableSkins.Selection.")-1),base) && throwable_skins::ParseId(valueStr,id))
                throwables.selections.emplace_back(base,id);
        }
        else if (key == "ProfileVisual.WinStreakEnabled") Config.ProfileVisual.winStreakEnabled=(valueStr=="1");
        else if (key == "ProfileVisual.WinStreakCount")
            std::snprintf(Config.ProfileVisual.winStreakCount,sizeof(Config.ProfileVisual.winStreakCount),"%d",
                std::max(1,profile_visual::ParsePoints(valueStr.c_str())));
        else if (key == "ProfileVisual.RankEnabled") mpEnabled = (valueStr == "1");
        else if (key == "ProfileVisual.BrRankEnabled") {splitRanks=true; brEnabled=(valueStr=="1");}
        else if (key == "ProfileVisual.BrRankPoints") brPoints=profile_visual::ParsePoints(valueStr.c_str());
        else if (key == "ProfileVisual.LevelEnabled") Config.ProfileVisual.levelEnabled = (valueStr == "1");
        else if (key == "ProfileVisual.RankTier") Config.ProfileVisual.rankTier = profile_visual::ClampTier(std::stoi(valueStr));
        else if (key == "ProfileVisual.RankMode") overlayMode = profile_visual::ClampMode(std::stoi(valueStr));
        else if (key == "ProfileVisual.Level") Config.ProfileVisual.level = static_cast<float>(profile_visual::ClampLevel(std::stof(valueStr)));
        else if (key == "ProfileVisual.NameEnabled") Config.ProfileVisual.nameEnabled = (valueStr == "1");
        else if (key == "ProfileVisual.RankPoints") mpPoints=profile_visual::ParsePoints(valueStr.c_str());
        else if (key == "ProfileVisual.DisplayNameHex") profile_visual::DecodeName(valueStr,Config.ProfileVisual.displayName);
        else if (key == "ProfileVisual.CopyMode") Config.ProfileVisual.copyMode = std::stoi(valueStr);
        else if (key == "ProfileVisual.CopyPlayer") Config.ProfileVisual.copyPlayer = static_cast<unsigned long long>(std::stoull(valueStr));
        else if (key == "ProfileVisual.CopyRank") Config.ProfileVisual.copyRank = std::stoi(valueStr);
        else if (key == "ProfileVisual.CopyLevel") Config.ProfileVisual.copyLevel = std::stoi(valueStr);
        else if (key == "ProfileVisual.CopyPoints") Config.ProfileVisual.copyPoints = profile_visual::ParsePoints(valueStr.c_str());
        else if (key == "ProfileVisual.CopyNameHex") profile_visual::DecodeName(valueStr,Config.ProfileVisual.copyName);
        else if (key == "ExtraMenu.Kinetic") Config.ExtraMenu.Kinetic = (valueStr == "1");
        else if (key == "ExtraMenu.Recoil") Config.ExtraMenu.Recoil = (valueStr == "1");
        else if (key == "ExtraMenu.Spread") Config.ExtraMenu.Spread = (valueStr == "1");
        else if (key == "ExtraMenu.Reload") Config.ExtraMenu.Reload = (valueStr == "1");
        else if (key == "ExtraMenu.Scope") Config.ExtraMenu.Scope = (valueStr == "1");
        else if (key == "ExtraMenu.Switch") Config.ExtraMenu.Switch = (valueStr == "1");
        else if (key == "ExtraMenu.Shake") Config.ExtraMenu.Shake = (valueStr == "1");
        else if (key == "ExtraMenu.Flash") Config.ExtraMenu.Flash = (valueStr == "1");
        else if (key == "ExtraMenu.Rpd") Config.ExtraMenu.Rpd = (valueStr == "1");
        else if (key == "ExtraMenu.Hit") Config.ExtraMenu.Hit = (valueStr == "1");
        else if (key == "ExtraMenu.HitboxScale") Config.ExtraMenu.HitboxScale = hitbox::NormalizeScale(std::stof(valueStr));
        else if (key == "ExtraMenu.Fire") Config.ExtraMenu.Fire = (valueStr == "1");
        else if (key == "ExtraMenu.NoSprintFire") Config.ExtraMenu.NoSprintFire = (valueStr == "1");
        else if (key == "ExtraMenu.Parachute") Config.ExtraMenu.Parachute = (valueStr == "1");
        else if (key == "ExtraMenu.NoCrouch") Config.ExtraMenu.NoCrouch = (valueStr == "1");
        else if (key == "ExtraMenu.Diving") Config.ExtraMenu.Diving = (valueStr == "1");
        else if (key == "ExtraMenu.WallHack") Config.ExtraMenu.WallHack = (valueStr == "1");
        else if (key == "ExtraMenu.RedWallhack") Config.ExtraMenu.RedWallhack = (valueStr == "1");
        else if (key == "ExtraMenu.RedWallhackRange") Config.ExtraMenu.RedWallhackRange = std::stof(valueStr);
        else if (key == "ExtraMenu.WallShot") Config.ExtraMenu.WallShot = (valueStr == "1");
        else if (key == "ExtraMenu.GhostMode") Config.ExtraMenu.GhostMode = (valueStr == "1");
        else if (key == "ExtraMenu.GhostSpeed") Config.ExtraMenu.GhostSpeed = std::stof(valueStr);
        else if (key == "ExtraMenu.Spinbot") Config.ExtraMenu.Spinbot = (valueStr == "1");
        else if (key == "ExtraMenu.SpinbotSpeed") Config.ExtraMenu.SpinbotSpeed = std::stof(valueStr);
        else if (key == "ExtraMenu.TPB") Config.ExtraMenu.TPB = (valueStr == "1");
        else if (key == "ExtraMenu.Blueprints") Config.ExtraMenu.Blueprints = (valueStr == "1");
        else if (key == "ExtraMenu.BlueprintTiers") BlueprintTierFilter::SetMask(static_cast<uint32_t>(std::stoul(valueStr)));
        else if (key == "ExtraMenu.CamoTest") Config.ExtraMenu.CamoTest = (valueStr == "1");
        else if (key == "ExtraMenu.CamoTestMode") Config.ExtraMenu.CamoTestMode = std::stoi(valueStr);
        else if(key.compare(0,11,"TriggerDot.")==0) {
            std::istringstream value(valueStr);
            if(key=="TriggerDot.Enabled") {hasCrosshairToggle=true;crosshairToggle=valueStr=="1";}
            else if(key=="TriggerDot.CenterDot") {hasCrosshair=true;loadedCrosshair.centerDot=valueStr=="1";}
            else if(key=="TriggerDot.Shape") {
                int index=0;hasCrosshair=true;
                if(value>>index && (value>>std::ws).eof() && index>=0 && index<=4)
                    loadedCrosshair.shape=static_cast<TriggerDotStyle::Shape>(index);
            } else {
                float* target=nullptr;
                if(key=="TriggerDot.Radius") target=&loadedCrosshair.radius;
                else if(key=="TriggerDot.Outline") target=&loadedCrosshair.outline;
                else if(key=="TriggerDot.Opacity") target=&loadedCrosshair.opacity;
                else if(key=="TriggerDot.Red") target=&loadedCrosshair.color[0];
                else if(key=="TriggerDot.Green") target=&loadedCrosshair.color[1];
                else if(key=="TriggerDot.Blue") target=&loadedCrosshair.color[2];
                else if(key=="TriggerDot.Gap") target=&loadedCrosshair.gap;
                else if(key=="TriggerDot.Thickness") target=&loadedCrosshair.thickness;
                else if(key=="TriggerDot.OffsetX") target=&loadedCrosshair.offsetX;
                else if(key=="TriggerDot.OffsetY") target=&loadedCrosshair.offsetY;
                else if(key=="TriggerDot.CenterDotRadius") target=&loadedCrosshair.centerDotRadius;
                else if(key=="TriggerDot.OutlineRed") target=&loadedCrosshair.outlineColor[0];
                else if(key=="TriggerDot.OutlineGreen") target=&loadedCrosshair.outlineColor[1];
                else if(key=="TriggerDot.OutlineBlue") target=&loadedCrosshair.outlineColor[2];
                if(target) {float parsed=0;hasCrosshair=true;if(value>>parsed && (value>>std::ws).eof()) *target=parsed;}
            }
        }
    }
    file.close();
    throwable_skins::Apply(throwables);
    profile_visual::LoadRanks(Config.ProfileVisual,mpEnabled,overlayMode,mpPoints,splitRanks,brEnabled,brPoints);
    if(Config.ProfileVisual.copyMode!=0 && Config.ProfileVisual.copyMode!=1) {
        Config.ProfileVisual.copyMode=-1;
        Config.ProfileVisual.copyPlayer=0;
        Config.ProfileVisual.copyRank=0;
        Config.ProfileVisual.copyLevel=0;
        Config.ProfileVisual.copyPoints=0;
        Config.ProfileVisual.copyName[0]=0;
    }
    Config.ProfileVisual.copyRank=std::clamp(Config.ProfileVisual.copyRank,0,100);
    Config.ProfileVisual.copyLevel=profile_visual::ClampLevel(static_cast<float>(Config.ProfileVisual.copyLevel));
    Config.ProfileVisual.copyPoints=profile_visual::ClampPoints(Config.ProfileVisual.copyPoints);
    Config.ExtraMenu.CamoTestMode=std::clamp(Config.ExtraMenu.CamoTestMode,1,10);
    if(hasCrosshair) TriggerDotStyle::appearance=loadedCrosshair;
    TriggerDotStyle::Normalize(TriggerDotStyle::appearance);
    if(hasCrosshairToggle) {
        auto settings=PhantomTrigger::GetSettings();settings.showDot=crosshairToggle;
        PhantomTrigger::SetSettings(settings);
    }
    if (!(Config.Aim.Cross >= 0.0f)) Config.Aim.Cross = 0.0f;
    if (Config.Aim.Cross > kMaxAimFovSize) Config.Aim.Cross = kMaxAimFovSize;
    Config.Aim.size = Config.Aim.Cross;
    if (!(Config.ESPMenu.WeaponItemDistance >= 0.0f)) Config.ESPMenu.WeaponItemDistance = 0.0f;
    if (Config.ESPMenu.WeaponItemDistance > 500.0f) Config.ESPMenu.WeaponItemDistance = 500.0f;
    if (!(Config.ExtraMenu.GhostSpeed >= 0.0f)) Config.ExtraMenu.GhostSpeed = 0.0f;
    if (Config.ExtraMenu.GhostSpeed > 50.0f) Config.ExtraMenu.GhostSpeed = 50.0f;
    if (!(Config.ExtraMenu.SpinbotSpeed >= 0.0f)) Config.ExtraMenu.SpinbotSpeed = 0.0f;
    if (Config.ExtraMenu.SpinbotSpeed > 1440.0f) Config.ExtraMenu.SpinbotSpeed = 1440.0f;
    hitbox::Publish(Config.ExtraMenu.Hit,Config.ExtraMenu.HitboxScale);
}

void SaveConfig() {
    std::string textfile = GetFilesDirPath(VM) + "/codmconfig.ini";
    std::ofstream file(textfile.c_str());

    if (!file.is_open()) {
        return;
    }

    file << "ESPMenu.isPlayerLine " << Config.ESPMenu.isPlayerLine << "\n";
    file << "ESPMenu.Box " << Config.ESPMenu.Box << "\n";
    file << "ESPMenu.Health " << Config.ESPMenu.Health << "\n";
    file << "ESPMenu.Name " << Config.ESPMenu.Name << "\n";
    file << "ESPMenu.Distance " << Config.ESPMenu.Distance << "\n";
    file << "ESPMenu.Count " << Config.ESPMenu.Count << "\n";
    file << "ESPMenu.Crosshair " << Config.ESPMenu.Crosshair << "\n";
    file << "ESPMenu.Aimline " << Config.ESPMenu.Aimline << "\n";
    file << "ESPMenu.Target " << Config.ESPMenu.Target << "\n";
    file << "ESPMenu.BoxType " << Config.ESPMenu.BoxType << "\n";
    file << "ESPMenu.HealthPosition " << Config.ESPMenu.HealthPosition << "\n";
    file << "ESPMenu.CrosshairType " << Config.ESPMenu.CrosshairType << "\n";
    file << "ESPMenu.EspStyle " << Config.ESPMenu.EspStyle << "\n";
    file << "ESPMenu.WeaponItem " << Config.ESPMenu.WeaponItem << "\n";
    file << "ESPMenu.WeaponItemDistance " << Config.ESPMenu.WeaponItemDistance << "\n";
    file << "ESPMenu.Airdrop " << Config.ESPMenu.Airdrop << "\n";
    file << "ESPMenu.Arsenal " << Config.ESPMenu.Arsenal << "\n";
    file << "ESPMenu.Chest " << Config.ESPMenu.Chest << "\n";
    file << "ESPMenu.HideClosed " << Config.ESPMenu.HideClosed << "\n";
    file << "Aim.size " << Config.Aim.Cross << "\n";
    file << "Aim.Cross " << Config.Aim.Cross << "\n";
    file << "Aim.AimAssistSize " << Config.Aim.AimAssistSize << "\n";
    file << "Aim.Aimbot360 " << Config.Aim.Aimbot360 << "\n";
    file << "Aim.AimSilent " << Config.Aim.AimSilent << "\n";
    file << "Aim.LauncherPrediction " << Config.Aim.LauncherPrediction << "\n";
    file << "Aim.JackalSilentAim " << Config.Aim.JackalSilentAim << "\n";
    file << "Aim.SilentWeaponFilter " << static_cast<int>(Config.Aim.SilentAimWeaponFilter) << "\n";
    file << "Aim.Target " << Config.Aim.Target << "\n";
    file << "Aim.Trigger " << Config.Aim.Trigger << "\n";
    file << "Aim.By " << Config.Aim.By << "\n";
    file << "ThrowableSkins.Enabled " << throwable_skins::Enabled() << "\n";
    for(const auto& selection:throwable_skins::Selections())
        file << "ThrowableSkins.Selection." << selection.first << " " << selection.second << "\n";
    file << "ProfileVisual.WinStreakEnabled " << Config.ProfileVisual.winStreakEnabled << "\n";
    file << "ProfileVisual.WinStreakCount " << profile_visual::ParsePoints(Config.ProfileVisual.winStreakCount) << "\n";
    file << "ProfileVisual.BrRankEnabled " << Config.ProfileVisual.brRankEnabled << "\n";
    file << "ProfileVisual.BrRankPoints " << profile_visual::ParsePoints(Config.ProfileVisual.brRankPoints) << "\n";
    file << "ProfileVisual.RankEnabled " << Config.ProfileVisual.rankEnabled << "\n";
    file << "ProfileVisual.LevelEnabled " << Config.ProfileVisual.levelEnabled << "\n";
    file << "ProfileVisual.RankTier " << profile_visual::ClampTier(Config.ProfileVisual.rankTier) << "\n";
    file << "ProfileVisual.RankMode " << profile_visual::ClampMode(Config.ProfileVisual.rankMode) << "\n";
    file << "ProfileVisual.Level " << profile_visual::ClampLevel(Config.ProfileVisual.level) << "\n";
    file << "ProfileVisual.NameEnabled " << Config.ProfileVisual.nameEnabled << "\n";
    file << "ProfileVisual.RankPoints " << profile_visual::ParsePoints(Config.ProfileVisual.rankPoints) << "\n";
    file << "ProfileVisual.DisplayNameHex " << profile_visual::EncodeName(Config.ProfileVisual.displayName) << "\n";
    file << "ProfileVisual.CopyMode " << Config.ProfileVisual.copyMode << "\n";
    file << "ProfileVisual.CopyPlayer " << Config.ProfileVisual.copyPlayer << "\n";
    file << "ProfileVisual.CopyRank " << std::clamp(Config.ProfileVisual.copyRank,0,100) << "\n";
    file << "ProfileVisual.CopyLevel " << profile_visual::ClampLevel(static_cast<float>(Config.ProfileVisual.copyLevel)) << "\n";
    file << "ProfileVisual.CopyPoints " << profile_visual::ClampPoints(Config.ProfileVisual.copyPoints) << "\n";
    file << "ProfileVisual.CopyNameHex " << profile_visual::EncodeName(Config.ProfileVisual.copyName) << "\n";
    file << "ExtraMenu.Kinetic " << Config.ExtraMenu.Kinetic << "\n";
    file << "ExtraMenu.Recoil " << Config.ExtraMenu.Recoil << "\n";
    file << "ExtraMenu.Spread " << Config.ExtraMenu.Spread << "\n";
    file << "ExtraMenu.Reload " << Config.ExtraMenu.Reload << "\n";
    file << "ExtraMenu.Scope " << Config.ExtraMenu.Scope << "\n";
    file << "ExtraMenu.Switch " << Config.ExtraMenu.Switch << "\n";
    file << "ExtraMenu.Shake " << Config.ExtraMenu.Shake << "\n";
    file << "ExtraMenu.Flash " << Config.ExtraMenu.Flash << "\n";
    file << "ExtraMenu.Rpd " << Config.ExtraMenu.Rpd << "\n";
    file << "ExtraMenu.Hit " << Config.ExtraMenu.Hit << "\n";
    file << "ExtraMenu.HitboxScale " << hitbox::NormalizeScale(Config.ExtraMenu.HitboxScale) << "\n";
    file << "ExtraMenu.Fire " << Config.ExtraMenu.Fire << "\n";
    file << "ExtraMenu.NoSprintFire " << Config.ExtraMenu.NoSprintFire << "\n";
    file << "ExtraMenu.Parachute " << Config.ExtraMenu.Parachute << "\n";
    file << "ExtraMenu.NoCrouch " << Config.ExtraMenu.NoCrouch << "\n";
    file << "ExtraMenu.Diving " << Config.ExtraMenu.Diving << "\n";
    file << "ExtraMenu.WallHack " << Config.ExtraMenu.WallHack << "\n";
    file << "ExtraMenu.RedWallhack " << Config.ExtraMenu.RedWallhack << "\n";
    file << "ExtraMenu.RedWallhackRange " << Config.ExtraMenu.RedWallhackRange << "\n";
    file << "ExtraMenu.WallShot " << Config.ExtraMenu.WallShot << "\n";
    file << "ExtraMenu.GhostMode " << Config.ExtraMenu.GhostMode << "\n";
    file << "ExtraMenu.GhostSpeed " << Config.ExtraMenu.GhostSpeed << "\n";
    file << "ExtraMenu.Spinbot " << Config.ExtraMenu.Spinbot << "\n";
    file << "ExtraMenu.SpinbotSpeed " << Config.ExtraMenu.SpinbotSpeed << "\n";
    file << "ExtraMenu.TPB " << Config.ExtraMenu.TPB << "\n";
    file << "ExtraMenu.Blueprints " << Config.ExtraMenu.Blueprints << "\n";
    file << "ExtraMenu.BlueprintTiers " << BlueprintTierFilter::GetMask() << "\n";
    file << "ExtraMenu.CamoTest " << Config.ExtraMenu.CamoTest << "\n";
    file << "ExtraMenu.CamoTestMode " << std::clamp(Config.ExtraMenu.CamoTestMode,1,10) << "\n";
    TriggerDotStyle::Normalize(TriggerDotStyle::appearance);
    file << "TriggerDot.Radius " << TriggerDotStyle::appearance.radius << "\n";
    file << "TriggerDot.Outline " << TriggerDotStyle::appearance.outline << "\n";
    file << "TriggerDot.Opacity " << TriggerDotStyle::appearance.opacity << "\n";
    file << "TriggerDot.Red " << TriggerDotStyle::appearance.color[0] << "\n";
    file << "TriggerDot.Green " << TriggerDotStyle::appearance.color[1] << "\n";
    file << "TriggerDot.Blue " << TriggerDotStyle::appearance.color[2] << "\n";
    file << "TriggerDot.Enabled " << PhantomTrigger::GetSettings().showDot << "\n";
    file << "TriggerDot.Shape " << static_cast<int>(TriggerDotStyle::appearance.shape) << "\n";
    file << "TriggerDot.Gap " << TriggerDotStyle::appearance.gap << "\n";
    file << "TriggerDot.Thickness " << TriggerDotStyle::appearance.thickness << "\n";
    file << "TriggerDot.OffsetX " << TriggerDotStyle::appearance.offsetX << "\n";
    file << "TriggerDot.OffsetY " << TriggerDotStyle::appearance.offsetY << "\n";
    file << "TriggerDot.CenterDot " << TriggerDotStyle::appearance.centerDot << "\n";
    file << "TriggerDot.CenterDotRadius " << TriggerDotStyle::appearance.centerDotRadius << "\n";
    file << "TriggerDot.OutlineRed " << TriggerDotStyle::appearance.outlineColor[0] << "\n";
    file << "TriggerDot.OutlineGreen " << TriggerDotStyle::appearance.outlineColor[1] << "\n";
    file << "TriggerDot.OutlineBlue " << TriggerDotStyle::appearance.outlineColor[2] << "\n";
    
    file.close();
}

#endif
