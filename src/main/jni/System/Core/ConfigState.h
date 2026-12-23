#pragma once
#include <cmath>
#include <stdexcept>
#include <type_traits>
namespace config_state {
inline nlohmann::json Save() {
    nlohmann::json state;
    state["Aim"]["Aimbot360"] = Config.Aim.Aimbot360;
    state["Aim"]["AimAssistSize"] = Config.Aim.AimAssistSize;
    state["Aim"]["AimSilent"] = Config.Aim.AimSilent;
    state["Aim"]["SilentAimWeaponFilter"] = Config.Aim.SilentAimWeaponFilter;
    state["Aim"]["LauncherPrediction"] = Config.Aim.LauncherPrediction;
    state["Aim"]["JackalSilentAim"] = Config.Aim.JackalSilentAim;
    state["Aim"]["Target"] = Config.Aim.Target;
    state["Aim"]["Trigger"] = Config.Aim.Trigger;
    state["Aim"]["By"] = Config.Aim.By;
    state["Aim"]["size"] = Config.Aim.size;
    state["Aim"]["Cross"] = Config.Aim.Cross;
    state["Aim"]["FpsLevel"] = Config.Aim.FpsLevel;
    state["Aim"]["FpsLevel1"] = Config.Aim.FpsLevel1;
    state["Aim"]["showFPSLevelSlider"] = Config.Aim.showFPSLevelSlider;
    state["Aim"]["FpsLevelUltra"] = Config.Aim.FpsLevelUltra;
    state["Aim"]["FpsLevelUltra1"] = Config.Aim.FpsLevelUltra1;
    state["Aim"]["showFPSLevelUltraSlider"] = Config.Aim.showFPSLevelUltraSlider;
    state["ESPMenu"]["Signal"] = Config.ESPMenu.Signal;
    state["ESPMenu"]["Alert"] = Config.ESPMenu.Alert;
    state["ESPMenu"]["Count"] = Config.ESPMenu.Count;
    state["ESPMenu"]["Name"] = Config.ESPMenu.Name;
    state["ESPMenu"]["isPlayerLine"] = Config.ESPMenu.isPlayerLine;
    state["ESPMenu"]["Target"] = Config.ESPMenu.Target;
    state["ESPMenu"]["BoxType"] = Config.ESPMenu.BoxType;
    state["ESPMenu"]["HealthPosition"] = Config.ESPMenu.HealthPosition;
    state["ESPMenu"]["CrosshairType"] = Config.ESPMenu.CrosshairType;
    state["ESPMenu"]["EspStyle"] = Config.ESPMenu.EspStyle;
    state["ESPMenu"]["Armor"] = Config.ESPMenu.Armor;
    state["ESPMenu"]["GrenadeWarn"] = Config.ESPMenu.GrenadeWarn;
    state["ESPMenu"]["BRClass"] = Config.ESPMenu.BRClass;
    state["ESPMenu"]["Vehicle"] = Config.ESPMenu.Vehicle;
    state["ESPMenu"]["VehicleHealth"] = Config.ESPMenu.VehicleHealth;
    state["ESPMenu"]["Box"] = Config.ESPMenu.Box;
    state["ESPMenu"]["Health"] = Config.ESPMenu.Health;
    state["ESPMenu"]["Distance"] = Config.ESPMenu.Distance;
    state["ESPMenu"]["Skeleton"] = Config.ESPMenu.Skeleton;
    state["ESPMenu"]["ShowFov"] = Config.ESPMenu.ShowFov;
    state["ESPMenu"]["Crosshair"] = Config.ESPMenu.Crosshair;
    state["ESPMenu"]["Aimline"] = Config.ESPMenu.Aimline;
    state["ESPMenu"]["WeaponItem"] = Config.ESPMenu.WeaponItem;
    state["ESPMenu"]["WeaponItemDistance"] = Config.ESPMenu.WeaponItemDistance;
    state["ESPMenu"]["Airdrop"] = Config.ESPMenu.Airdrop;
    state["ESPMenu"]["Arsenal"] = Config.ESPMenu.Arsenal;
    state["ESPMenu"]["Chest"] = Config.ESPMenu.Chest;
    state["ESPMenu"]["HideClosed"] = Config.ESPMenu.HideClosed;
    state["ExtraMenu"]["SmartReload"] = Config.ExtraMenu.SmartReload;
    state["ExtraMenu"]["NoGravity"] = Config.ExtraMenu.NoGravity;
    state["ExtraMenu"]["NoGravityScale"] = Config.ExtraMenu.NoGravityScale;
    state["ExtraMenu"]["ClearTerrain"] = Config.ExtraMenu.ClearTerrain;
    state["ExtraMenu"]["BlackSky"] = Config.ExtraMenu.BlackSky;
    state["ExtraMenu"]["Execute"] = Config.ExtraMenu.Execute;
    state["ExtraMenu"]["NoSmoke"] = Config.ExtraMenu.NoSmoke;
    state["ExtraMenu"]["UnliAmmo"] = Config.ExtraMenu.UnliAmmo;
    state["ExtraMenu"]["VehicleScale"] = Config.ExtraMenu.VehicleScale;
    state["ExtraMenu"]["SpeedhackX"] = Config.ExtraMenu.SpeedhackX;
    state["ExtraMenu"]["CameraPov"] = Config.ExtraMenu.CameraPov;
    state["ExtraMenu"]["CameraPovSize"] = Config.ExtraMenu.CameraPovSize;
    state["ExtraMenu"]["LongSlide"] = Config.ExtraMenu.LongSlide;
    state["ExtraMenu"]["UnliSlide"] = Config.ExtraMenu.UnliSlide;
    state["ExtraMenu"]["NoWingsuit"] = Config.ExtraMenu.NoWingsuit;
    state["ExtraMenu"]["WalkUnderWater"] = Config.ExtraMenu.WalkUnderWater;
    state["ExtraMenu"]["NoCrouch"] = Config.ExtraMenu.NoCrouch;
    state["ExtraMenu"]["NoSlideFatigue"] = Config.ExtraMenu.NoSlideFatigue;
    state["ExtraMenu"]["FastPickup"] = Config.ExtraMenu.FastPickup;
    state["ExtraMenu"]["PickupRange"] = std::isfinite(Config.ExtraMenu.PickupRange)
        ? std::clamp(Config.ExtraMenu.PickupRange, 1.f, 3.f) : 1.f;
    state["ExtraMenu"]["FlySpeed"] = Config.ExtraMenu.FlySpeed;
    state["ExtraMenu"]["UnlimitedFly"] = Config.ExtraMenu.UnlimitedFly;
    state["ExtraMenu"]["Frame"] = Config.ExtraMenu.Frame;
    state["ExtraMenu"]["HighFps"] = Config.ExtraMenu.HighFps;
    state["ExtraMenu"]["Fps"] = Config.ExtraMenu.Fps;
    state["ExtraMenu"]["FastArmorPlate"] = Config.ExtraMenu.FastArmorPlate;
    state["ExtraMenu"]["Grap"] = Config.ExtraMenu.Grap;
    state["ExtraMenu"]["Grapss"] = Config.ExtraMenu.Grapss;
    state["ExtraMenu"]["AutoJumpFire"] = Config.ExtraMenu.AutoJumpFire;
    state["ExtraMenu"]["Spectatex"] = Config.ExtraMenu.Spectatex;
    state["ExtraMenu"]["Attachment"] = Config.ExtraMenu.Attachment;
    state["ExtraMenu"]["Blueprints"] = Config.ExtraMenu.Blueprints;
    state["ExtraMenu"]["ClearDisplay"] = Config.ExtraMenu.ClearDisplay;
    state["ExtraMenu"]["ResetGuest"] = Config.ExtraMenu.ResetGuest;
    state["ExtraMenu"]["RedWallhack"] = Config.ExtraMenu.RedWallhack;
    state["ExtraMenu"]["RedWallhackRange"] = Config.ExtraMenu.RedWallhackRange;
    state["ExtraMenu"]["Spread"] = Config.ExtraMenu.Spread;
    state["ExtraMenu"]["Fire"] = Config.ExtraMenu.Fire;
    state["ExtraMenu"]["NoSprintFire"] = Config.ExtraMenu.NoSprintFire;
    state["ExtraMenu"]["Diving"] = Config.ExtraMenu.Diving;
    state["ExtraMenu"]["Recoil"] = Config.ExtraMenu.Recoil;
    state["ExtraMenu"]["Reload"] = Config.ExtraMenu.Reload;
    state["ExtraMenu"]["Shake"] = Config.ExtraMenu.Shake;
    state["ExtraMenu"]["Scope"] = Config.ExtraMenu.Scope;
    state["ExtraMenu"]["Switch"] = Config.ExtraMenu.Switch;
    state["ExtraMenu"]["Flash"] = Config.ExtraMenu.Flash;
    state["ExtraMenu"]["Hit"] = Config.ExtraMenu.Hit;
    state["ExtraMenu"]["HitboxScale"] = Config.ExtraMenu.HitboxScale;
    state["ExtraMenu"]["Rpd"] = Config.ExtraMenu.Rpd;
    state["ExtraMenu"]["Parachute"] = Config.ExtraMenu.Parachute;
    state["ExtraMenu"]["WallHack"] = Config.ExtraMenu.WallHack;
    state["ExtraMenu"]["Kinetic"] = Config.ExtraMenu.Kinetic;
    state["ExtraMenu"]["WallShot"] = Config.ExtraMenu.WallShot;
    state["ExtraMenu"]["GhostMode"] = Config.ExtraMenu.GhostMode;
    state["ExtraMenu"]["GhostSpeed"] = Config.ExtraMenu.GhostSpeed;
    state["ExtraMenu"]["Spinbot"] = Config.ExtraMenu.Spinbot;
    state["ExtraMenu"]["SpinbotSpeed"] = Config.ExtraMenu.SpinbotSpeed;
    state["ExtraMenu"]["TPB"] = Config.ExtraMenu.TPB;
    state["ExtraMenu"]["CamoTest"] = Config.ExtraMenu.CamoTest;
    state["ExtraMenu"]["CamoTestMode"] = Config.ExtraMenu.CamoTestMode;
    state["ProfileCopy"]["Mode"] = Config.ProfileVisual.copyMode;
    state["ProfileCopy"]["Player"] = Config.ProfileVisual.copyPlayer;
    state["ProfileCopy"]["Rank"] = Config.ProfileVisual.copyRank;
    state["ProfileCopy"]["Level"] = Config.ProfileVisual.copyLevel;
    state["ProfileCopy"]["Points"] = Config.ProfileVisual.copyPoints;
    state["ProfileCopy"]["Name"] = std::string(Config.ProfileVisual.copyName);
    state["CP"] = std::string(Config.ProfileVisual.cpAmount);
    return state;
}
inline void Load(const nlohmann::json& state) {
    if(!state.is_object()) throw std::runtime_error("Invalid config state");
    auto next = Config;
    if(state.contains("Aim") && state["Aim"].contains("Aimbot360")) {
        next.Aim.Aimbot360=state["Aim"]["Aimbot360"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("AimAssistSize")) {
        const auto value=state["Aim"]["AimAssistSize"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.Aim.AimAssistSize=static_cast<float>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("AimSilent")) {
        next.Aim.AimSilent=state["Aim"]["AimSilent"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("SilentAimWeaponFilter")) {
        const auto value=state["Aim"]["SilentAimWeaponFilter"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.Aim.SilentAimWeaponFilter=static_cast<ESilentAimWeapon>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("LauncherPrediction")) {
        next.Aim.LauncherPrediction=state["Aim"]["LauncherPrediction"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("JackalSilentAim")) {
        next.Aim.JackalSilentAim=state["Aim"]["JackalSilentAim"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("Target")) {
        const auto value=state["Aim"]["Target"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.Aim.Target=static_cast<EAimTarget>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("Trigger")) {
        const auto value=state["Aim"]["Trigger"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.Aim.Trigger=static_cast<EAimTrigger>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("By")) {
        const auto value=state["Aim"]["By"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>1 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.Aim.By=static_cast<EAim>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("size")) {
        const auto value=state["Aim"]["size"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.Aim.size=static_cast<float>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("Cross")) {
        const auto value=state["Aim"]["Cross"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.Aim.Cross=static_cast<float>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("FpsLevel")) {
        next.Aim.FpsLevel=state["Aim"]["FpsLevel"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("FpsLevel1")) {
        const auto value=state["Aim"]["FpsLevel1"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.Aim.FpsLevel1=static_cast<float>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("showFPSLevelSlider")) {
        next.Aim.showFPSLevelSlider=state["Aim"]["showFPSLevelSlider"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("FpsLevelUltra")) {
        next.Aim.FpsLevelUltra=state["Aim"]["FpsLevelUltra"].get<bool>();
    }
    if(state.contains("Aim") && state["Aim"].contains("FpsLevelUltra1")) {
        const auto value=state["Aim"]["FpsLevelUltra1"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.Aim.FpsLevelUltra1=static_cast<float>(value);
    }
    if(state.contains("Aim") && state["Aim"].contains("showFPSLevelUltraSlider")) {
        next.Aim.showFPSLevelUltraSlider=state["Aim"]["showFPSLevelUltraSlider"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Signal")) {
        next.ESPMenu.Signal=state["ESPMenu"]["Signal"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Alert")) {
        next.ESPMenu.Alert=state["ESPMenu"]["Alert"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Count")) {
        next.ESPMenu.Count=state["ESPMenu"]["Count"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Name")) {
        next.ESPMenu.Name=state["ESPMenu"]["Name"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("isPlayerLine")) {
        next.ESPMenu.isPlayerLine=state["ESPMenu"]["isPlayerLine"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Target")) {
        const auto value=state["ESPMenu"]["Target"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.ESPMenu.Target=static_cast<LineTarget>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("BoxType")) {
        const auto value=state["ESPMenu"]["BoxType"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>3 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.ESPMenu.BoxType=static_cast<EspBoxType>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("HealthPosition")) {
        const auto value=state["ESPMenu"]["HealthPosition"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>1 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.ESPMenu.HealthPosition=static_cast<EspHealthPosition>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("CrosshairType")) {
        const auto value=state["ESPMenu"]["CrosshairType"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.ESPMenu.CrosshairType=static_cast<CrosshairTarget>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("EspStyle")) {
        const auto value=state["ESPMenu"]["EspStyle"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        if(value<0 || value>2 || std::floor(value)!=value) throw std::runtime_error("Invalid setting option");
        next.ESPMenu.EspStyle=static_cast<EspStyleTarget>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Armor")) {
        next.ESPMenu.Armor=state["ESPMenu"]["Armor"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("GrenadeWarn")) {
        next.ESPMenu.GrenadeWarn=state["ESPMenu"]["GrenadeWarn"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("BRClass")) {
        next.ESPMenu.BRClass=state["ESPMenu"]["BRClass"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Vehicle")) {
        next.ESPMenu.Vehicle=state["ESPMenu"]["Vehicle"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("VehicleHealth")) {
        next.ESPMenu.VehicleHealth=state["ESPMenu"]["VehicleHealth"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Box")) {
        next.ESPMenu.Box=state["ESPMenu"]["Box"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Health")) {
        next.ESPMenu.Health=state["ESPMenu"]["Health"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Distance")) {
        next.ESPMenu.Distance=state["ESPMenu"]["Distance"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Skeleton")) {
        next.ESPMenu.Skeleton=state["ESPMenu"]["Skeleton"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("ShowFov")) {
        next.ESPMenu.ShowFov=state["ESPMenu"]["ShowFov"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Crosshair")) {
        next.ESPMenu.Crosshair=state["ESPMenu"]["Crosshair"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Aimline")) {
        next.ESPMenu.Aimline=state["ESPMenu"]["Aimline"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("WeaponItem")) {
        next.ESPMenu.WeaponItem=state["ESPMenu"]["WeaponItem"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("WeaponItemDistance")) {
        const auto value=state["ESPMenu"]["WeaponItemDistance"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ESPMenu.WeaponItemDistance=static_cast<float>(value);
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Airdrop")) {
        next.ESPMenu.Airdrop=state["ESPMenu"]["Airdrop"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Arsenal")) {
        next.ESPMenu.Arsenal=state["ESPMenu"]["Arsenal"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("Chest")) {
        next.ESPMenu.Chest=state["ESPMenu"]["Chest"].get<bool>();
    }
    if(state.contains("ESPMenu") && state["ESPMenu"].contains("HideClosed")) {
        next.ESPMenu.HideClosed=state["ESPMenu"]["HideClosed"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("SmartReload")) {
        next.ExtraMenu.SmartReload=state["ExtraMenu"]["SmartReload"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoGravity")) {
        next.ExtraMenu.NoGravity=state["ExtraMenu"]["NoGravity"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoGravityScale")) {
        const auto value=state["ExtraMenu"]["NoGravityScale"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.NoGravityScale=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("ClearTerrain")) {
        next.ExtraMenu.ClearTerrain=state["ExtraMenu"]["ClearTerrain"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("BlackSky")) {
        next.ExtraMenu.BlackSky=state["ExtraMenu"]["BlackSky"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Execute")) {
        next.ExtraMenu.Execute=state["ExtraMenu"]["Execute"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoSmoke")) {
        next.ExtraMenu.NoSmoke=state["ExtraMenu"]["NoSmoke"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("UnliAmmo")) {
        next.ExtraMenu.UnliAmmo=state["ExtraMenu"]["UnliAmmo"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("VehicleScale")) {
        const auto value=state["ExtraMenu"]["VehicleScale"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.VehicleScale=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("SpeedhackX")) {
        next.ExtraMenu.SpeedhackX=state["ExtraMenu"]["SpeedhackX"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("CameraPov")) {
        next.ExtraMenu.CameraPov=state["ExtraMenu"]["CameraPov"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("CameraPovSize")) {
        const auto value=state["ExtraMenu"]["CameraPovSize"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.CameraPovSize=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("LongSlide")) {
        next.ExtraMenu.LongSlide=state["ExtraMenu"]["LongSlide"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("UnliSlide")) {
        next.ExtraMenu.UnliSlide=state["ExtraMenu"]["UnliSlide"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoWingsuit")) {
        next.ExtraMenu.NoWingsuit=state["ExtraMenu"]["NoWingsuit"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("WalkUnderWater")) {
        next.ExtraMenu.WalkUnderWater=state["ExtraMenu"]["WalkUnderWater"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoCrouch")) {
        next.ExtraMenu.NoCrouch=state["ExtraMenu"]["NoCrouch"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoSlideFatigue")) {
        next.ExtraMenu.NoSlideFatigue=state["ExtraMenu"]["NoSlideFatigue"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("FastPickup")) {
        next.ExtraMenu.FastPickup=state["ExtraMenu"]["FastPickup"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("PickupRange")) {
        const auto value=state["ExtraMenu"]["PickupRange"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.PickupRange=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("FlySpeed")) {
        const auto value=state["ExtraMenu"]["FlySpeed"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.FlySpeed=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("UnlimitedFly")) {
        next.ExtraMenu.UnlimitedFly=state["ExtraMenu"]["UnlimitedFly"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Frame")) {
        next.ExtraMenu.Frame=state["ExtraMenu"]["Frame"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("HighFps")) {
        next.ExtraMenu.HighFps=state["ExtraMenu"]["HighFps"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Fps")) {
        next.ExtraMenu.Fps=state["ExtraMenu"]["Fps"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("FastArmorPlate")) {
        next.ExtraMenu.FastArmorPlate=state["ExtraMenu"]["FastArmorPlate"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Grap")) {
        next.ExtraMenu.Grap=state["ExtraMenu"]["Grap"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Grapss")) {
        next.ExtraMenu.Grapss=state["ExtraMenu"]["Grapss"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("AutoJumpFire")) {
        next.ExtraMenu.AutoJumpFire=state["ExtraMenu"]["AutoJumpFire"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Spectatex")) {
        next.ExtraMenu.Spectatex=state["ExtraMenu"]["Spectatex"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Attachment")) {
        next.ExtraMenu.Attachment=state["ExtraMenu"]["Attachment"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Blueprints")) {
        next.ExtraMenu.Blueprints=state["ExtraMenu"]["Blueprints"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("ClearDisplay")) {
        next.ExtraMenu.ClearDisplay=state["ExtraMenu"]["ClearDisplay"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("ResetGuest")) {
        next.ExtraMenu.ResetGuest=state["ExtraMenu"]["ResetGuest"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("RedWallhack")) {
        next.ExtraMenu.RedWallhack=state["ExtraMenu"]["RedWallhack"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("RedWallhackRange")) {
        const auto value=state["ExtraMenu"]["RedWallhackRange"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.RedWallhackRange=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Spread")) {
        next.ExtraMenu.Spread=state["ExtraMenu"]["Spread"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Fire")) {
        next.ExtraMenu.Fire=state["ExtraMenu"]["Fire"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("NoSprintFire")) {
        next.ExtraMenu.NoSprintFire=state["ExtraMenu"]["NoSprintFire"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Diving")) {
        next.ExtraMenu.Diving=state["ExtraMenu"]["Diving"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Recoil")) {
        next.ExtraMenu.Recoil=state["ExtraMenu"]["Recoil"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Reload")) {
        next.ExtraMenu.Reload=state["ExtraMenu"]["Reload"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Shake")) {
        next.ExtraMenu.Shake=state["ExtraMenu"]["Shake"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Scope")) {
        next.ExtraMenu.Scope=state["ExtraMenu"]["Scope"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Switch")) {
        next.ExtraMenu.Switch=state["ExtraMenu"]["Switch"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Flash")) {
        next.ExtraMenu.Flash=state["ExtraMenu"]["Flash"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Hit")) {
        next.ExtraMenu.Hit=state["ExtraMenu"]["Hit"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("HitboxScale")) {
        const auto value=state["ExtraMenu"]["HitboxScale"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.HitboxScale=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Rpd")) {
        next.ExtraMenu.Rpd=state["ExtraMenu"]["Rpd"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Parachute")) {
        next.ExtraMenu.Parachute=state["ExtraMenu"]["Parachute"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("WallHack")) {
        next.ExtraMenu.WallHack=state["ExtraMenu"]["WallHack"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Kinetic")) {
        next.ExtraMenu.Kinetic=state["ExtraMenu"]["Kinetic"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("WallShot")) {
        next.ExtraMenu.WallShot=state["ExtraMenu"]["WallShot"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("GhostMode")) {
        next.ExtraMenu.GhostMode=state["ExtraMenu"]["GhostMode"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("GhostSpeed")) {
        const auto value=state["ExtraMenu"]["GhostSpeed"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.GhostSpeed=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("Spinbot")) {
        next.ExtraMenu.Spinbot=state["ExtraMenu"]["Spinbot"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("SpinbotSpeed")) {
        const auto value=state["ExtraMenu"]["SpinbotSpeed"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.SpinbotSpeed=static_cast<float>(value);
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("TPB")) {
        next.ExtraMenu.TPB=state["ExtraMenu"]["TPB"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("CamoTest")) {
        next.ExtraMenu.CamoTest=state["ExtraMenu"]["CamoTest"].get<bool>();
    }
    if(state.contains("ExtraMenu") && state["ExtraMenu"].contains("CamoTestMode")) {
        const auto value=state["ExtraMenu"]["CamoTestMode"].get<double>();
        if(!std::isfinite(value) || value < -2147483648.0 || value > 2147483647.0) throw std::runtime_error("Invalid numeric setting");
        next.ExtraMenu.CamoTestMode=static_cast<int>(value);
    }
    if(state.contains("ProfileCopy") && state["ProfileCopy"].is_object()) {
        const auto& copy=state["ProfileCopy"];
        if(copy.contains("Mode")) {
            const auto mode=copy["Mode"].get<double>();
            if(!std::isfinite(mode) || mode < -1 || mode > 1) throw std::runtime_error("Invalid copy mode");
            const int value=static_cast<int>(mode);
            next.ProfileVisual.copyMode=(value==0||value==1)?value:-1;
        }
        if(copy.contains("Player")) {
            const auto player=copy["Player"].get<double>();
            if(!std::isfinite(player) || player < 0 || player > 18446744073709551615.0) throw std::runtime_error("Invalid copy player");
            next.ProfileVisual.copyPlayer=static_cast<unsigned long long>(player);
        }
        if(copy.contains("Rank")) {
            const auto rank=copy["Rank"].get<double>();
            if(!std::isfinite(rank)) throw std::runtime_error("Invalid copy rank");
            next.ProfileVisual.copyRank=std::clamp(static_cast<int>(rank),0,100);
        }
        if(copy.contains("Level")) {
            const auto level=copy["Level"].get<double>();
            if(!std::isfinite(level)) throw std::runtime_error("Invalid copy level");
            next.ProfileVisual.copyLevel=std::clamp(static_cast<int>(level),1,500);
        }
        if(copy.contains("Points")) {
            const auto points=copy["Points"].get<double>();
            if(!std::isfinite(points)) throw std::runtime_error("Invalid copy points");
            next.ProfileVisual.copyPoints=std::clamp(static_cast<int>(points),0,9999999);
        }
        if(copy.contains("Name")) {
            auto name=copy["Name"].get<std::string>();
            if(name.size()>39) name.resize(39);
            std::snprintf(next.ProfileVisual.copyName,sizeof(next.ProfileVisual.copyName),"%s",name.c_str());
        }
    }
    if(state.contains("CP")) {
        auto text=state["CP"].get<std::string>();
        if(text.size()>20 || text.find_first_not_of("0123456789")!=std::string::npos) throw std::runtime_error("Invalid CP display");
        std::snprintf(next.ProfileVisual.cpAmount,sizeof(next.ProfileVisual.cpAmount),"%s",text.c_str());
    }
    Config=next;
}
}
