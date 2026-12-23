#pragma once
#include <algorithm>
#include <cstdio>

#include <iomanip>
#include "../Hooks/FrameRate.h"
#include "../Hooks/SlideFatigue.h"
#include "../Hooks/Pickup.h"
#include <sstream>
#include <ctime>

#include "../foxcheats/include/json.hpp"
#include "../../Hacks/Feature/Init_Hacks.h"
#include "../../BlueprintTierFilter.h"
#include "../../Lite/ProfileVisual.h"
#include "../../Trigger/TriggerDotStyle.h"
#include "../../Trigger/TriggerRuntime.h"
#include "../Hooks/Hitbox.h"
#include "../../Skin/ThrowableConfig.h"
#include "ConfigState.h"
#include "ConfigStorage.h"
#include "CosmeticPreferences.h"
#include "../Hooks/GunsmithCamos.h"

// Externals defined in Main.cpp
extern float menu[4];
extern bool isJumpAdjustmentEnabled;
extern float jumpHeightMultiplier;
extern bool SnowB;
extern float SnowBsize;
extern bool isSpeedHackEnabled;
extern float speedHackMultiplier;

std::string androidFilesDir = "/storage/emulated/0/Android/data/com.garena.game.codm/files/";

bool SaveConfiguration(const std::string& filename) {
    std::lock_guard<std::mutex> lock(cosmeticCatalogMutex);
    if(filename=="_startup") return false;
    nlohmann::json config;
    config["State"] = config_state::Save();
    config["GunsmithCamos"]["Enabled"]=gunsmith_camos::Requested();
    config["GunsmithCamos"]["Choices"]=nlohmann::json::array();
    for(const auto& choice:gunsmith_camos::Choices())
        config["GunsmithCamos"]["Choices"].push_back({{"Base",choice.base},{"Weapon",choice.weapon},{"Camo",choice.camo},{"Active",choice.active}});
    const auto trigger=PhantomTrigger::GetSettings();
    config["TriggerSettings"]={{"Enabled",trigger.enabled},{"Mode",static_cast<int>(trigger.mode)},
        {"ShowDot",trigger.showDot},{"DelayMode",static_cast<int>(trigger.delayMode)},
        {"Min",trigger.delayMinMs},{"Max",trigger.delayMaxMs}};
    config["Cosmetics"]["Selections"] = sBool;
    config["Cosmetics"]["Weapons"] = savedWeaponSelections;
    config["Cosmetics"]["Camo"] = savedCamoSelection;
    config["Cosmetics"]["Target"] = g_selectedTargetCharIndex>=0 && static_cast<std::size_t>(g_selectedTargetCharIndex)<g_targetCharacters.size() ? g_targetCharacters[g_selectedTargetCharIndex].name : "";
    const auto frames=frame_rate::Configured(Config.Aim.FpsLevel,Config.Aim.FpsLevel1,Config.Aim.FpsLevelUltra,Config.Aim.FpsLevelUltra1);
    config["FrameRate"]["Custom"]=frames.custom;
    config["FrameRate"]["Regular"]=frames.regular;
    config["FrameRate"]["Ultra"]=frames.ultra;
    config["FrameRate"]["High"]=frames.high;

    config["ESPMenu"]["Box"] = Config.ESPMenu.Box;
    config["ESPMenu"]["Name"] = Config.ESPMenu.Name;
    config["ESPMenu"]["Health"] = Config.ESPMenu.Health;
    config["ESPMenu"]["Distance"] = Config.ESPMenu.Distance;
    config["ESPMenu"]["Target"] = static_cast<int>(Config.ESPMenu.Target);
    config["ESPMenu"]["BoxType"] = static_cast<int>(Config.ESPMenu.BoxType);
    config["ESPMenu"]["HealthPosition"] = static_cast<int>(Config.ESPMenu.HealthPosition);
    config["ESPMenu"]["CrosshairType"] = static_cast<int>(Config.ESPMenu.CrosshairType);
    config["ESPMenu"]["EspStyle"] = static_cast<int>(Config.ESPMenu.EspStyle);
    config["ESPMenu"]["WeaponItem"] = Config.ESPMenu.WeaponItem;
    config["ESPMenu"]["WeaponItemDistance"] = Config.ESPMenu.WeaponItemDistance;
    config["ESPMenu"]["Airdrop"] = Config.ESPMenu.Airdrop;
    config["ESPMenu"]["Arsenal"] = Config.ESPMenu.Arsenal;
    config["ESPMenu"]["Chest"] = Config.ESPMenu.Chest;
    config["ESPMenu"]["HideClosed"] = Config.ESPMenu.HideClosed;
    
    config["Aim"]["Aimbot360"] = Config.Aim.Aimbot360;
    config["Aim"]["AimSilent"] = Config.Aim.AimSilent;
    config["Aim"]["AimAssistSize"] = Config.Aim.AimAssistSize;
    config["Aim"]["SilentWeaponFilter"] = static_cast<int>(Config.Aim.SilentAimWeaponFilter);
    config["Aim"]["LauncherPrediction"] = Config.Aim.LauncherPrediction;
    config["Aim"]["JackalSilentAim"] = Config.Aim.JackalSilentAim;
    config["Aim"]["Target"] = static_cast<int>(Config.Aim.Target);
    config["Aim"]["Trigger"] = static_cast<int>(Config.Aim.Trigger);
    config["Aim"]["By"] = static_cast<int>(Config.Aim.By);
    config["Aim"]["Cross"] = Config.Aim.Cross;
    config["Aim"]["size"] = Config.Aim.Cross;

    config["ThrowableSkins"]["Enabled"] = throwable_skins::Enabled();
    config["ThrowableSkins"]["Selections"] = nlohmann::json::array();
    for(const auto& selection:throwable_skins::Selections())
        config["ThrowableSkins"]["Selections"].push_back({{"Base",selection.first},{"Config",selection.second}});
    config["ProfileVisual"]["WinStreakEnabled"] = Config.ProfileVisual.winStreakEnabled;
    config["ProfileVisual"]["WinStreakCount"] = profile_visual::ParsePoints(Config.ProfileVisual.winStreakCount);
    config["ProfileVisual"]["BrRankEnabled"] = Config.ProfileVisual.brRankEnabled;
    config["ProfileVisual"]["BrRankPoints"] = profile_visual::ParsePoints(Config.ProfileVisual.brRankPoints);
    config["ProfileVisual"]["RankEnabled"] = Config.ProfileVisual.rankEnabled;
    config["ProfileVisual"]["LevelEnabled"] = Config.ProfileVisual.levelEnabled;
    config["ProfileVisual"]["RankTier"] = profile_visual::ClampTier(Config.ProfileVisual.rankTier);
    config["ProfileVisual"]["RankMode"] = profile_visual::ClampMode(Config.ProfileVisual.rankMode);
    config["ProfileVisual"]["Level"] = profile_visual::ClampLevel(Config.ProfileVisual.level);
    config["ProfileVisual"]["NameEnabled"] = Config.ProfileVisual.nameEnabled;
    config["ProfileVisual"]["RankPoints"] = profile_visual::ParsePoints(Config.ProfileVisual.rankPoints);
    config["ProfileVisual"]["DisplayName"] = std::string(Config.ProfileVisual.displayName);
    config["ProfileVisual"]["CopyMode"] = Config.ProfileVisual.copyMode;
    config["ProfileVisual"]["CopyPlayer"] = Config.ProfileVisual.copyPlayer;
    config["ProfileVisual"]["CopyRank"] = std::clamp(Config.ProfileVisual.copyRank, 0, 100);
    config["ProfileVisual"]["CopyLevel"] = profile_visual::ClampLevel(static_cast<float>(Config.ProfileVisual.copyLevel));
    config["ProfileVisual"]["CopyPoints"] = profile_visual::ClampPoints(Config.ProfileVisual.copyPoints);
    config["ProfileVisual"]["CopyName"] = std::string(Config.ProfileVisual.copyName);

    config["ExtraMenu"]["Flash"] = Config.ExtraMenu.Flash;
    config["ExtraMenu"]["Diving"] = Config.ExtraMenu.Diving;
    config["ExtraMenu"]["Fire"] = Config.ExtraMenu.Fire;
    config["ExtraMenu"]["UnliAmmo"] = Config.ExtraMenu.UnliAmmo;
    config["ExtraMenu"]["NoSprintFire"] = Config.ExtraMenu.NoSprintFire;
    config["ExtraMenu"]["Hit"] = Config.ExtraMenu.Hit;
    config["ExtraMenu"]["HitboxScale"] = hitbox::NormalizeScale(Config.ExtraMenu.HitboxScale);
    config["ExtraMenu"]["Rpd"] = Config.ExtraMenu.Rpd;
    config["ExtraMenu"]["Parachute"] = Config.ExtraMenu.Parachute;
    config["ExtraMenu"]["NoCrouch"] = Config.ExtraMenu.NoCrouch;
    config["ExtraMenu"]["NoSlideFatigue"] = Config.ExtraMenu.NoSlideFatigue;
    config["ExtraMenu"]["FastPickup"] = Config.ExtraMenu.FastPickup;
    config["ExtraMenu"]["PickupRange"] = pickup::NormalizeRange(Config.ExtraMenu.PickupRange);
    config["ExtraMenu"]["Recoil"] = Config.ExtraMenu.Recoil;
    config["ExtraMenu"]["Shake"] = Config.ExtraMenu.Shake;
    config["ExtraMenu"]["Spread"] = Config.ExtraMenu.Spread;
    config["ExtraMenu"]["Reload"] = Config.ExtraMenu.Reload;
    config["ExtraMenu"]["Scope"] = Config.ExtraMenu.Scope;
    config["ExtraMenu"]["Switch"] = Config.ExtraMenu.Switch;
    config["ExtraMenu"]["KineticArmor"] = Config.ExtraMenu.Kinetic;
    config["ExtraMenu"]["Blueprints"] = Config.ExtraMenu.Blueprints;
    config["ExtraMenu"]["BlueprintTiers"] = BlueprintTierFilter::GetMask();
    config["ExtraMenu"]["CamoTest"] = Config.ExtraMenu.CamoTest;
    config["ExtraMenu"]["CamoTestMode"] = std::clamp(Config.ExtraMenu.CamoTestMode, 1, 10);
    config["ExtraMenu"]["WallShot"] = Config.ExtraMenu.WallShot;
    config["ExtraMenu"]["GhostMode"] = Config.ExtraMenu.GhostMode;
    config["ExtraMenu"]["GhostSpeed"] = Config.ExtraMenu.GhostSpeed;
    config["ExtraMenu"]["Spinbot"] = Config.ExtraMenu.Spinbot;
    config["ExtraMenu"]["SpinbotSpeed"] = Config.ExtraMenu.SpinbotSpeed;
    config["ExtraMenu"]["TPB"] = Config.ExtraMenu.TPB;
    auto& dotStyle = TriggerDotStyle::appearance;
    TriggerDotStyle::Normalize(dotStyle);
    config["TriggerDot"]["Radius"] = dotStyle.radius;
    config["TriggerDot"]["Outline"] = dotStyle.outline;
    config["TriggerDot"]["Opacity"] = dotStyle.opacity;
    config["TriggerDot"]["Red"] = dotStyle.color[0];
    config["TriggerDot"]["Green"] = dotStyle.color[1];
    config["TriggerDot"]["Blue"] = dotStyle.color[2];
    config["TriggerDot"]["Enabled"]=PhantomTrigger::GetSettings().showDot;
    config["TriggerDot"]["Shape"]=static_cast<int>(dotStyle.shape);
    config["TriggerDot"]["Gap"]=dotStyle.gap;
    config["TriggerDot"]["Thickness"]=dotStyle.thickness;
    config["TriggerDot"]["OffsetX"]=dotStyle.offsetX;
    config["TriggerDot"]["OffsetY"]=dotStyle.offsetY;
    config["TriggerDot"]["CenterDot"]=dotStyle.centerDot;
    config["TriggerDot"]["CenterDotRadius"]=dotStyle.centerDotRadius;
    config["TriggerDot"]["OutlineRed"]=dotStyle.outlineColor[0];
    config["TriggerDot"]["OutlineGreen"]=dotStyle.outlineColor[1];
    config["TriggerDot"]["OutlineBlue"]=dotStyle.outlineColor[2];

    config["isJumpAdjustmentEnabled"] = isJumpAdjustmentEnabled;
    config["jumpHeightMultiplier"] = jumpHeightMultiplier;
    config["SnowB"] = SnowB;
    config["SnowBsize"] = SnowBsize;
    config["isSpeedHackEnabled"] = isSpeedHackEnabled;
    config["speedHackMultiplier"] = speedHackMultiplier;

    config["menu"][0] = menu[0];
    config["menu"][1] = menu[1];
    config["menu"][2] = menu[2];

    return config_storage::Write(filename,config);

}

bool LoadConfiguration(const std::string& filename) {
    std::lock_guard<std::mutex> lock(cosmeticCatalogMutex);
    if(filename=="_startup") return false;
    const auto previous=Config;
    try {
        std::ifstream file(config_storage::Path(filename));
        if (!file.is_open()) {
            file.open(androidFilesDir+"configs/"+filename+".json");
            if(!file.is_open()) return false;
        }

        nlohmann::json config;
        file >> config;
        if(!config.is_object()) return false;
        if(config.contains("State")) { const auto original=Config; config_state::Load(config["State"]); Config=original; }
        auto trigger=PhantomTrigger::GetSettings();
        if(config.contains("TriggerSettings")) {
            const auto& stored=config.at("TriggerSettings");
            trigger.enabled=stored.at("Enabled").get<bool>();
            const auto mode=stored.at("Mode").get<int>(),delayMode=stored.at("DelayMode").get<int>();
            if(mode<0 || mode>1 || delayMode<0 || delayMode>1) return false;
            trigger.mode=static_cast<PhantomTrigger::Mode>(mode);
            trigger.delayMode=static_cast<PhantomTrigger::DelayMode>(delayMode);
            trigger.showDot=stored.at("ShowDot").get<bool>();
            trigger.delayMinMs=stored.at("Min").get<int>();trigger.delayMaxMs=stored.at("Max").get<int>();
            PhantomTrigger::NormalizeDelay(trigger);
        }
        std::vector<gunsmith_camos::Choice> camoChoices;
        bool camosEnabled=false;
        if(config.contains("GunsmithCamos")) {
            const auto& stored=config.at("GunsmithCamos");
            camosEnabled=stored.at("Enabled").get<bool>();
            const auto& values=stored.at("Choices");
            if(!values.is_array() || values.size()>1000) return false;
            std::map<unsigned,bool> bases;
            for(const auto& value:values) {
                gunsmith_camos::Choice choice{value.at("Base").get<unsigned>(),value.at("Weapon").get<unsigned>(),
                    value.at("Camo").get<unsigned>(),value.at("Active").get<bool>()};
                if(!choice.base || !choice.weapon || !choice.camo || choice.base>0x7FFFFFFFu || choice.weapon>0x7FFFFFFFu || choice.camo>0x7FFFFFFFu || (!choice.active && (choice.camo==choice.base || choice.camo==choice.weapon)) || !bases.emplace(choice.base,true).second) return false;
                camoChoices.push_back(choice);
            }
        }
        auto selections=sBool;
        auto weaponSelections=savedWeaponSelections;
        auto camo=savedCamoSelection;
        auto target=savedCosmeticTarget;
        if(config.contains("Cosmetics")) {
            const auto& cosmetics=config.at("Cosmetics");
            selections=cosmetics.at("Selections").get<decltype(sBool)>();
            weaponSelections=cosmetics.value("Weapons",decltype(savedWeaponSelections){});
            if(weaponSelections.size()>1000) return false;
            camo=cosmetics.at("Camo").get<int>();
            target=cosmetics.at("Target").get<std::string>();
            if(camo<0 || camo>7 || selections.size()>10000 || target.size()>512) return false;
        }
        const auto throwables=throwable_skins::ReadJson(config);

        if (config.contains("ESPMenu")) {
            Config.ESPMenu.Box = config["ESPMenu"]["Box"].get<bool>();
            Config.ESPMenu.Name = config["ESPMenu"]["Name"].get<bool>();
            Config.ESPMenu.Health = config["ESPMenu"]["Health"].get<bool>();
            Config.ESPMenu.Distance = config["ESPMenu"]["Distance"].get<bool>();
            if (config["ESPMenu"].contains("Target")) Config.ESPMenu.Target = static_cast<LineTarget>(config["ESPMenu"]["Target"].get<int>());
            if (config["ESPMenu"].contains("BoxType")) Config.ESPMenu.BoxType = static_cast<EspBoxType>(config["ESPMenu"]["BoxType"].get<int>());
            if (config["ESPMenu"].contains("HealthPosition")) Config.ESPMenu.HealthPosition = static_cast<EspHealthPosition>(config["ESPMenu"]["HealthPosition"].get<int>());
            if (config["ESPMenu"].contains("CrosshairType")) Config.ESPMenu.CrosshairType = static_cast<CrosshairTarget>(config["ESPMenu"]["CrosshairType"].get<int>());
            if (config["ESPMenu"].contains("EspStyle")) Config.ESPMenu.EspStyle = static_cast<EspStyleTarget>(config["ESPMenu"]["EspStyle"].get<int>());
            Config.ESPMenu.WeaponItem = config["ESPMenu"].value("WeaponItem", false);
            Config.ESPMenu.WeaponItemDistance = std::clamp(config["ESPMenu"].value("WeaponItemDistance", 150.0f), 0.0f, 500.0f);
            Config.ESPMenu.Airdrop = config["ESPMenu"].value("Airdrop", false);
            Config.ESPMenu.Arsenal = config["ESPMenu"].value("Arsenal", false);
            Config.ESPMenu.Chest = config["ESPMenu"].value("Chest", false);
            Config.ESPMenu.HideClosed = config["ESPMenu"].value("HideClosed", true);
        }

        if (config.contains("Aim")) {
            Config.Aim.Aimbot360 = config["Aim"]["Aimbot360"].get<bool>();
            Config.Aim.AimSilent = config["Aim"]["AimSilent"].get<bool>();
            Config.Aim.LauncherPrediction = config["Aim"].value("LauncherPrediction", true);
            Config.Aim.JackalSilentAim = config["Aim"].value("JackalSilentAim", true);
            Config.Aim.AimAssistSize = config["Aim"]["AimAssistSize"].get<float>();
            Config.Aim.Target = static_cast<EAimTarget>(config["Aim"]["Target"].get<int>());
            Config.Aim.Trigger = static_cast<EAimTrigger>(config["Aim"]["Trigger"].get<int>());
            Config.Aim.By = static_cast<EAim>(config["Aim"]["By"].get<int>());
            if (config["Aim"].contains("SilentWeaponFilter")) {
                const int filter = config["Aim"]["SilentWeaponFilter"].get<int>();
                Config.Aim.SilentAimWeaponFilter = (filter >= SilentAimAllWeapons && filter <= SilentAimLaunchersOnly)
                    ? static_cast<ESilentAimWeapon>(filter) : SilentAimAllWeapons;
            }
            // Cross is the FOV slider value; legacy profiles only stored
            // "size", so fall back to it. Keep both fields in sync.
            if (config["Aim"].contains("Cross")) {
                Config.Aim.Cross = config["Aim"]["Cross"].get<float>();
            } else if (config["Aim"].contains("size")) {
                Config.Aim.Cross = config["Aim"]["size"].get<float>();
            }
            if (Config.Aim.Cross < 0.0f || Config.Aim.Cross > kMaxAimFovSize) {
                Config.Aim.Cross = Config.Aim.Cross < 0.0f ? 0.0f : kMaxAimFovSize;
            }
            Config.Aim.size = Config.Aim.Cross;
        }

        if (config.contains("ProfileVisual") && config["ProfileVisual"].is_object()) {
            const auto& visual = config["ProfileVisual"];
            Config.ProfileVisual.winStreakEnabled = visual.value("WinStreakEnabled",false);
            std::snprintf(Config.ProfileVisual.winStreakCount,sizeof(Config.ProfileVisual.winStreakCount),"%d",
                std::max(1,profile_visual::ClampPoints(visual.value("WinStreakCount",1))));

            profile_visual::LoadRanks(Config.ProfileVisual, visual.value("RankEnabled",false),
                visual.value("RankMode",0), visual.value("RankPoints",10000),
                visual.contains("BrRankEnabled"), visual.value("BrRankEnabled",false),
                visual.value("BrRankPoints",10000));
            Config.ProfileVisual.levelEnabled = visual.value("LevelEnabled",false);
            Config.ProfileVisual.rankTier = profile_visual::ClampTier(visual.value("RankTier",6));
            Config.ProfileVisual.level = static_cast<float>(profile_visual::ClampLevel(visual.value("Level",350.f)));
            Config.ProfileVisual.nameEnabled = visual.value("NameEnabled",false);
            profile_visual::CopyName(Config.ProfileVisual.displayName,visual.value("DisplayName",std::string{"PLAYER"}));
            Config.ProfileVisual.copyMode = visual.value("CopyMode", -1);
            if (Config.ProfileVisual.copyMode != 0 && Config.ProfileVisual.copyMode != 1)
                Config.ProfileVisual.copyMode = -1;
            Config.ProfileVisual.copyPlayer = visual.value("CopyPlayer", static_cast<unsigned long long>(0));
            Config.ProfileVisual.copyRank = std::clamp(visual.value("CopyRank", 0), 0, 100);
            Config.ProfileVisual.copyLevel = profile_visual::ClampLevel(static_cast<float>(visual.value("CopyLevel", 1)));
            Config.ProfileVisual.copyPoints = profile_visual::ClampPoints(visual.value("CopyPoints", 0));
            profile_visual::CopyName(Config.ProfileVisual.copyName, visual.value("CopyName", std::string{}));
        }

        if (config.contains("ExtraMenu")) {
            Config.ExtraMenu.Flash = config["ExtraMenu"]["Flash"].get<bool>();
            Config.ExtraMenu.Diving = config["ExtraMenu"]["Diving"].get<bool>();
            Config.ExtraMenu.Fire = config["ExtraMenu"]["Fire"].get<bool>();
            Config.ExtraMenu.UnliAmmo = config["ExtraMenu"].value("UnliAmmo", false);
            Config.ExtraMenu.NoSprintFire = config["ExtraMenu"].value("NoSprintFire", false);
            Config.ExtraMenu.Hit = config["ExtraMenu"]["Hit"].get<bool>();
            Config.ExtraMenu.HitboxScale = hitbox::NormalizeScale(config["ExtraMenu"].value("HitboxScale",hitbox::defaultScale));
            hitbox::Publish(Config.ExtraMenu.Hit,Config.ExtraMenu.HitboxScale);
            Config.ExtraMenu.Rpd = config["ExtraMenu"]["Rpd"].get<bool>();
            Config.ExtraMenu.Parachute = config["ExtraMenu"]["Parachute"].get<bool>();
            Config.ExtraMenu.NoCrouch = config["ExtraMenu"].value("NoCrouch", false);
            Config.ExtraMenu.NoSlideFatigue = config["ExtraMenu"].value("NoSlideFatigue", false);
            slide_fatigue::Publish(Config.ExtraMenu.NoSlideFatigue);
            Config.ExtraMenu.Recoil = config["ExtraMenu"]["Recoil"].get<bool>();
            Config.ExtraMenu.Shake = config["ExtraMenu"]["Shake"].get<bool>();
            Config.ExtraMenu.Spread = config["ExtraMenu"]["Spread"].get<bool>();
            Config.ExtraMenu.Reload = config["ExtraMenu"]["Reload"].get<bool>();
            Config.ExtraMenu.Scope = config["ExtraMenu"]["Scope"].get<bool>();
            Config.ExtraMenu.Switch = config["ExtraMenu"]["Switch"].get<bool>();
            Config.ExtraMenu.Kinetic = config["ExtraMenu"].value("Kinetic",config["ExtraMenu"].value("KineticArmor",false));
            if (config["ExtraMenu"].contains("Blueprints"))
                Config.ExtraMenu.Blueprints = config["ExtraMenu"]["Blueprints"].get<bool>();
            if (config["ExtraMenu"].contains("BlueprintTiers"))
                BlueprintTierFilter::SetMask(config["ExtraMenu"]["BlueprintTiers"].get<uint32_t>());
            Config.ExtraMenu.CamoTest = config["ExtraMenu"].value("CamoTest", false);
            Config.ExtraMenu.CamoTestMode = std::clamp(config["ExtraMenu"].value("CamoTestMode", 1), 1, 10);
            Config.ExtraMenu.WallShot = config["ExtraMenu"].value("WallShot", false);
            Config.ExtraMenu.GhostMode = config["ExtraMenu"].value("GhostMode", false);
            Config.ExtraMenu.GhostSpeed = std::clamp(config["ExtraMenu"].value("GhostSpeed", 10.0f), 0.0f, 50.0f);
            Config.ExtraMenu.Spinbot = config["ExtraMenu"].value("Spinbot", false);
            Config.ExtraMenu.SpinbotSpeed = std::clamp(config["ExtraMenu"].value("SpinbotSpeed", 720.0f), 0.0f, 1440.0f);
            Config.ExtraMenu.TPB = config["ExtraMenu"].value("TPB", false);
        }

        if (config.contains("TriggerDot") && config["TriggerDot"].is_object()) {
            TriggerDotStyle::Appearance loaded{};
            const auto& stored=config["TriggerDot"];
            const auto number=[&](const char* name,float& target) {
                const auto value=stored.find(name);
                if(value!=stored.end() && value->is_number()) target=value->get<float>();
            };
            number("Radius",loaded.radius);number("Outline",loaded.outline);number("Opacity",loaded.opacity);
            number("Red",loaded.color[0]);number("Green",loaded.color[1]);number("Blue",loaded.color[2]);
            number("Gap",loaded.gap);number("Thickness",loaded.thickness);
            number("OffsetX",loaded.offsetX);number("OffsetY",loaded.offsetY);
            number("CenterDotRadius",loaded.centerDotRadius);
            number("OutlineRed",loaded.outlineColor[0]);number("OutlineGreen",loaded.outlineColor[1]);number("OutlineBlue",loaded.outlineColor[2]);
            const auto shape=stored.find("Shape"),center=stored.find("CenterDot"),enabled=stored.find("Enabled");
            if(shape!=stored.end() && shape->is_number_integer()) {
                const auto value=shape->get<double>();
                if(value>=0 && value<=4) loaded.shape=static_cast<TriggerDotStyle::Shape>(static_cast<int>(value));
            }
            if(center!=stored.end() && center->is_boolean()) loaded.centerDot=center->get<bool>();
            TriggerDotStyle::Normalize(loaded);TriggerDotStyle::appearance=loaded;
            if(enabled!=stored.end()) {
                auto settings=PhantomTrigger::GetSettings();
                settings.showDot=enabled->is_boolean()?enabled->get<bool>():false;
                PhantomTrigger::SetSettings(settings);
            }
        }

        if(config.contains("FrameRate")&&config["FrameRate"].is_object()) {
            const auto& stored=config["FrameRate"];
            auto frames=frame_rate::Configured(stored.value("Custom",false),stored.value("Regular",60.f),stored.value("Ultra",false),stored.value("High",240.f));
            Config.Aim.FpsLevel=frames.custom;Config.Aim.FpsLevel1=frames.regular;
            Config.Aim.FpsLevelUltra=frames.ultra;Config.Aim.FpsLevelUltra1=frames.high;
            frame_rate::Publish(frames);
        }
        if (config.contains("isJumpAdjustmentEnabled"))
            isJumpAdjustmentEnabled = config["isJumpAdjustmentEnabled"].get<bool>();
        if (config.contains("jumpHeightMultiplier"))
            jumpHeightMultiplier = config["jumpHeightMultiplier"].get<float>();
        if (config.contains("SnowB"))
            SnowB = config["SnowB"].get<bool>();
        if (config.contains("SnowBsize"))
            SnowBsize = config["SnowBsize"].get<float>();
        if (config.contains("isSpeedHackEnabled"))
            isSpeedHackEnabled = config["isSpeedHackEnabled"].get<bool>();
        if (config.contains("speedHackMultiplier"))
            speedHackMultiplier = config["speedHackMultiplier"].get<float>();

        if (config.contains("menu")) {
            menu[0] = config["menu"][0].get<float>();
            menu[1] = config["menu"][1].get<float>();
            menu[2] = config["menu"][2].get<float>();
        }

        bool fastPickup = false;
        float pickupRange = pickup::defaultRange;
        const auto extra = config.find("ExtraMenu");
        if (extra != config.end() && extra->is_object()) {
            const auto fast = extra->find("FastPickup");
            const auto range = extra->find("PickupRange");
            if (fast != extra->end() && fast->is_boolean()) fastPickup = fast->get<bool>();
            if (range != extra->end() && range->is_number()) pickupRange = pickup::NormalizeRange(range->get<float>());
        }
        Config.ExtraMenu.FastPickup = fastPickup;
        Config.ExtraMenu.PickupRange = pickupRange;
        pickup::Publish(fastPickup, pickupRange);
        if(config.contains("State")) config_state::Load(config["State"]);
        frame_rate::Publish(frame_rate::Configured(Config.Aim.FpsLevel,Config.Aim.FpsLevel1,Config.Aim.FpsLevelUltra,Config.Aim.FpsLevelUltra1));
        throwable_skins::Apply(throwables);
        gunsmith_camos::Restore(camoChoices);gunsmith_camos::Enable(camosEnabled);
        if(config.contains("TriggerSettings")) PhantomTrigger::SetSettings(trigger);
        clearRestoredCamo=savedCamoSelection!=0 && camo==0;
        sBool=std::move(selections);savedWeaponSelections=std::move(weaponSelections);
        savedCamoSelection=camo;savedCosmeticTarget=target;
        pendingCosmeticRestore=config.contains("Cosmetics");
        ++cosmeticRestoreGeneration;
        return true;
    }
    catch (const std::exception& e) {
        Config=previous;
        return false;
    }
}
