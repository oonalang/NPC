#pragma once

float SlideRange;
bool isExecute;

enum TouchPhase {
    Began = 0,
    Moved = 1,
    Stationary = 2,
    Ended = 3,
    Canceled = 4,
};

enum TouchType {
    Direct = 0,
    Indirect = 1,
    Stylus = 2,
};

struct Touch {
    int m_FingerId;
    Vector2 m_Position;
    Vector2 m_RawPosition;
    Vector2 m_PositionDelta;
    float m_TimeDelta;
    int m_TapCount;
    TouchPhase m_Phase;
    TouchType m_Type;
    float m_Pressure;
    float m_maximumPossiblePressure;
    float m_Radius;
    float m_RadiusVariance;
    float m_AltitudeAngle;
    float m_AzimuthAngle;
};

enum LineTarget {
    Top = 0,
    Center = 1,
    Bottom = 2
};

enum EspBoxType {
    Fill = 0,
    Outline = 1,
    Corner = 2,
    ThreeD = 3
};

enum EspHealthPosition {
    HealthTop = 0,
    HealthSide = 1
};

enum CrosshairTarget {
    Normal = 0,
    Circle = 1,
    Cross = 2
};

enum EspStyleTarget {
    EspStyleNone = 0,
    EspStyle3DSphere = 1,
    EspStylePlayerSignal = 2
};

enum EAim {
  Distance = 0,
  Crosshair = 1
};

enum EAimTarget {
    Heads = 0,
    Chests = 1,
    Body = 2
};

enum EAimTrigger {
    None = 0,
    Shooting = 1,
    Scoping = 2
};

// Maximum FOV radius (px) offered by the menus. Config.Aim.Cross holds the
// selected value; 0 at runtime means unbounded (see isInsideFOV).
inline constexpr float kMaxAimFovSize = 1000.0f;

// Which weapon categories Silent Aim bends. The zero value is the default
// for existing configs, which have no stored filter.
enum ESilentAimWeapon {
    SilentAimAllWeapons = 0,
    SilentAimShotgunsOnly = 1,
    SilentAimLaunchersOnly = 2,
};

struct sConfig {
        float Pline;
		float Bline;
		float PskelLine;
		float BskelLine;
        bool TeleportEnemy = false;
        bool UnlimitedAmmo;
    struct sInitImGui {
        uintptr_t thiz;
    };
    sInitImGui ImGuiMenu{0};
    
struct sWeaponAim {
        bool Aimbot360;
        float AimAssistSize;
        bool AimSilent;
        ESilentAimWeapon SilentAimWeaponFilter;
        bool LauncherPrediction = true;
        bool JackalSilentAim = true;
        EAimTarget Target;
        EAimTrigger Trigger;
        EAim By;
        float size;
        float Cross;
        
         // Frame Rate Controls
        bool FpsLevel;
        float FpsLevel1;
        bool showFPSLevelSlider;

        bool FpsLevelUltra;              // New: toggle for Ultra FPS
        float FpsLevelUltra1 = 240.0f;   // Default Ultra FPS value
        bool showFPSLevelUltraSlider;    // New: show Ultra FPS slider
    };
    sWeaponAim Aim{0};
    
    struct sESPMenuLineScale {
        float lineSize;
    };
    sESPMenuLineScale sESPMenuLineScale{0};
    
    struct sESPMenu {
        bool Signal;
        bool Alert;
        bool Count;
        bool Name;
        bool isPlayerLine;
        LineTarget Target;
        EspBoxType BoxType;
        EspHealthPosition HealthPosition;
        CrosshairTarget CrosshairType;
        EspStyleTarget EspStyle;
        bool Armor;
        bool GrenadeWarn;
        bool BRClass;
        bool Vehicle;
        bool VehicleHealth;
        bool Box;
        bool Health;
        bool Distance;
        bool Skeleton;
        bool ShowFov;
        bool Crosshair;
        bool Aimline;
        bool WeaponItem;
        float WeaponItemDistance = 150.0f;
        bool Airdrop;
        bool Arsenal;
        bool Chest;
        bool HideClosed = true;
    };
    sESPMenu ESPMenu{0};
    
    struct sColorsESPPLAYER {
    float *LinePLAYER;
    float *BoxPLAYER;
    float *NamePLAYER;
    float *HealthPLAYER;
    float *DistancePLAYER;
    float *SkeletonPLAYER;
};
sColorsESPPLAYER sColorsESPPLAYER{0};

struct sColorsESPBOT {
    float *LineBOT;
    float *BoxBOT;
    float *NameBOT;
    float *HealthBOT;
    float *DistanceBOT;
    float *SkeletonBOT;
};
sColorsESPBOT sColorsESPBOT{0};
    
    struct sColorsESPOTHERS {
        float *PovOTHERS;
    };
    sColorsESPOTHERS sColorsESPOTHERS{0};
    
    struct sExtraMenu {
        bool SmartReload;
        bool NoGravity;
        float NoGravityScale = 1.0f;
        bool ClearTerrain;
        bool BlackSky;
        bool Execute;
        bool NoSmoke;
        bool UnliAmmo;
        float VehicleScale = 1.0f;
        bool SpeedhackX;
        bool CameraPov;
        float CameraPovSize;
        bool LongSlide;
        bool UnliSlide;
        bool NoWingsuit;
        bool WalkUnderWater;
        bool NoCrouch;
        bool NoSlideFatigue;
        bool FastPickup = false;
        float PickupRange = 1.f;
        float FlySpeed = 1.0f;
        bool UnlimitedFly;
        bool Frame;
        bool HighFps;
        bool Fps;
        bool FastArmorPlate;
        bool Grap;
        bool Grapss;
        bool AutoJumpFire;
        bool Spectatex;
        bool Attachment;
		bool Blueprints;
		bool ClearDisplay;
		bool ResetGuest;
		bool RedWallhack;
		float RedWallhackRange = 50.f;
    	bool Spread;
    	bool Fire;
        bool NoSprintFire;
    	bool Diving;
        bool Recoil;
        bool Reload;
        bool Shake;
        bool Scope;
        bool Switch;
        bool Flash;
        bool Hit;
        float HitboxScale = 1.f;
        bool Rpd;
        bool Parachute;
		        bool WallHack;
		bool Kinetic;
        bool WallShot;
        bool GhostMode = false;
        float GhostSpeed = 10.0f;
        bool Spinbot = false;
        float SpinbotSpeed = 720.0f;
        bool TPB = false;
        bool CamoTest;
        int CamoTestMode = 1;
    };
    sExtraMenu ExtraMenu{0};

    struct sProfileVisual {
        bool rankEnabled = false;
        bool brRankEnabled = false;
        char brRankPoints[12] = "10000";
        bool winStreakEnabled = false;
        char winStreakCount[8] = "1";
        bool levelEnabled = false;
        int rankTier = 6;
        int rankMode = 0;
        float level = 350.f;
        bool nameEnabled = false;
        bool topRankEnabled = false;
        char rankPoints[12] = "10000";
        char displayName[40] = "PLAYER";
        char cpAmount[21]{};
        int copyMode = -1;
        unsigned long long copyPlayer = 0;
        int copyRank = 0;
        int copyLevel = 0;
        int copyPoints = 0;
        char copyName[40]{};
    };
    sProfileVisual ProfileVisual{};

	struct sColorsESP {
	
        float *Vehicle;
    };
    sColorsESP ColorsESP{0};
};

sConfig Config{0};
