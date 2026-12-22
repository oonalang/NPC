#include "../../Trigger/NativeDriver.h"
#include "../../Security/Access.h"
#include "../../Runtime/ManagedRead.h"
#include "LauncherPrediction.h"
#pragma clang diagnostic push
#pragma ide diagnostic ignored "OCDFAInspection"
#pragma once
#include "ToString.h"
#include "Icon.h"
#include "../XPremium/Skeleton.h"

#include <malloc.h>
#include <errno.h>
#include <stdarg.h>
#include <array>
#include <vector>


#define RAD2DEG( x )  ( (float)(x) * (float)(180.f / IM_PI) )
#define DEG2RAD( x ) ( (float)(x) * (float)(IM_PI / 180.f) )

extern ImFont* F50;
extern float speedHackMultiplier;

namespace font {
    extern ImFont* inter_semibold;
}

void SmartReloadMarkShotFired();

void (*oWeaponFireComponent_Instant_CreateBulletLine)(uintptr_t thiz, Vector3 startPos, Vector3 dir, bool isDualFire) = nullptr;
void (*oWeaponFireComponent_Instant_CreateBulletProjectile)(void* thiz, Vector3 startPos, Vector3 dir, void* weaponImpact, int itemID, int flySmokeAssetID, bool enableVirtualStartPos, Vector3 virtualStartPos) = nullptr;
// Dump 1.6.59: WeaponFireComponent_InstantSpread.CalcWeaponBulletFire Slot 103
// RVA 0xD5472C4 (ref List<ImpactInfo> is pointer-to-pointer in IL2CPP ABI) and
// WeaponFireComponent_RocketWeapon.CalcInitVelocity Slot 100 RVA 0xD560BF0.
// Shotguns fire through the InstantSpread overrides and launchers are in
// the Projectile hierarchy, so neither path reaches the Instant
// CreateBulletLine/CreateBulletProjectile hooks above.
bool (*oWeaponFireComponent_InstantSpread_CalcWeaponBulletFire)(void* thiz, Vector3 startPos, Vector3 dir, void** impactList, float checkRange, bool resetThroughParams) = nullptr;
Vector3 (*oWeaponFireComponent_RocketWeapon_CalcInitVelocity)(void* thiz) = nullptr;
Vector3 (*oWeaponFireComponent_VehicleCannon_CalcInitVelocity)(void* thiz) = nullptr;
Vector3 (*oWeaponFireComponent_VehicleHeavyGun_CalcInitVelocity)(void* thiz) = nullptr;
Vector3 (*oWeaponFireComponent_VehicleRPG_CalcInitVelocity)(void* thiz) = nullptr;

void DrawText1(ImDrawList *draw, const std::string &text, const Vector2 &position, ImU32 color, float fontSize) {
    draw->AddText(NULL, fontSize, {position.x, position.y}, color, text.c_str());
}

void DrawTextWithBorder1(ImDrawList *draw, const std::string &text, const Vector2 &position, ImU32 textColor, ImU32 borderColor, float fontSize) {
    float borderSize = 1.0f;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            if (x == 0 && y == 0)
                continue;
            DrawText1(draw, text, {position.x + x * borderSize, position.y + y * borderSize}, borderColor, fontSize);
        }
    }
    DrawText1(draw, text, position, textColor, fontSize);
}

#include "System/Hooks/ThrowableAlert.h"
#include "System/Hooks/ArmorEsp.h"
#include "BRClassEsp.h"
#include "NoGravity.h"
#include "ESPItems.h"
#include "ContainerESP.h"

void RotateTriangle(std::array<Vector3, 3> & points, float rotation) {
    const auto points_center = (points.at(0) + points.at(1) + points.at(2)) / 3;
    for (auto & point : points) {
        point = point - points_center;
        const auto temp_x = point.x;
        const auto temp_y = point.y;
        const auto theta = DEG2RAD(rotation);
        const auto c = cosf(theta);
        const auto s = sinf(theta);
        point.x = temp_x * c - temp_y * s;
        point.y = temp_x * s + temp_y * c;
        point = point + points_center;
    }
}

void VectorAnglesRadar(Vector3 & forward, Vector3 & angles) {
    if (forward.x == 0.f && forward.y == 0.f) {
        angles.x = forward.z > 0.f ? -90.f : 90.f;
        angles.y = 0.f;
    } else {
        angles.x = RAD2DEG(atan2(-forward.z, forward.Magnitude(forward)));
        angles.y = RAD2DEG(atan2(forward.y, forward.x));
    }
    angles.z = 0.f;
}

char extra[30];
int atas, kanan;

static inline int ColorToU8(float v) {
    if (v <= 1.0f) v *= 255.0f;
    if (v < 0.0f) v = 0.0f;
    if (v > 255.0f) v = 255.0f;
    return (int)(v + 0.5f);
}

int32_t ToColor(float *col) {
    if (!col) return IM_COL32(255, 255, 255, 255);
    return IM_COL32(
        ColorToU8(col[0]),
        ColorToU8(col[1]),
        ColorToU8(col[2]),
        ColorToU8(col[3])
    );
}

int totalBots, totalEnemies;
bool isEspReady;

static inline void ApplySpeedhack() {
    static float lastAppliedScale = 1.0f;
    const float targetScale = !license::Allows(license::Capability::Features) || speedHackMultiplier <= 0.0f ? 1.0f : speedHackMultiplier;
    if (fabsf(targetScale - lastAppliedScale) <= 0.001f) return;

    auto Time_set_timeScale = reinterpret_cast<void (*)(float)>(Class_Time_set_timeScale);
    if (!Time_set_timeScale) return;

    Time_set_timeScale(targetScale);
    lastAppliedScale = targetScale;
}

struct AimTargetRef {
    uintptr_t ptr = 0;
    bool vehicle = false;
};

static constexpr float kVehicleAimHeight = 0.8f;

// Dump 1.6.59: AttackableTarget.m_AttackableInfo is 0x78 and
// AttackableTargetInfo.m_Camp is 0x58. Reading the field avoids calling the
// LBP-encoded get_Camp method.
static int TargetCamp(uintptr_t target) {
    if (!target) return 0;
    const auto info = *(uintptr_t *)(target + Class_AttackableTarget_m_AttackableInfo);
    if (!Tools::IsPtrValid((void *)info)) return 0;
    return *(int *)(info + Class_AttackableTargetInfo_m_Camp);
}

static uintptr_t LocalPawnVehicle(uintptr_t localPawn) {
    if (!localPawn) return 0;
    const auto vehicle = *(uintptr_t *)(localPawn + Class_Pawn_m_CurrentVehicle);
    return Tools::IsPtrValid((void *)vehicle) ? vehicle : 0;
}

static bool LocalPawnInJackal(uintptr_t localPawn) {
    const auto vehicle = LocalPawnVehicle(localPawn);
    return vehicle && ((PhysicsVehicle *)vehicle)->vehicleType() == eVehicleType_JetFighter;
}

static bool IsEnemyVehicle(PhysicsVehicle *vehicle, int localCamp) {
    if (!localCamp || !Tools::IsPtrValid(vehicle)) return false;
    const float health = vehicle->get_Health();
    if (!std::isfinite(health) || health <= 0.0f) return false;
    const int camp = TargetCamp((uintptr_t)vehicle);
    return camp != 0 && camp != localCamp;
}

static bool VehicleAimPoint(PhysicsVehicle *vehicle, Vector3 &point) {
    auto transform = vehicle ? vehicle->get_transform() : nullptr;
    if (!transform) return false;
    point = transform->get_position();
    if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) return false;
    point.y += kVehicleAimHeight;
    return true;
}

// Same bounds checks as DrawVehicleESP.
template <typename Fn>
static void ForEachVehicle(BaseGame *game, Fn &&fn) {
    auto listPtr = reinterpret_cast<List<PhysicsVehicle *> **>((uintptr_t)game + Class_BaseGame__m_AllVehicles);
    if (!Tools::IsPtrValid(listPtr)) return;
    List<PhysicsVehicle *> *list = *listPtr;
    if (!Tools::IsPtrValid(list)) return;
    const int count = list->getSize();
    if (count <= 0 || count > 1024 || !Tools::IsPtrValid(list->items)) return;
    if (list->items->getLength() < count) return;
    PhysicsVehicle **vehicles = (PhysicsVehicle **)list->getItems();
    if (!Tools::IsPtrValid(vehicles)) return;
    for (int i = 0; i < count; ++i) fn(vehicles[i]);
}

static bool AimPointForTarget(uintptr_t target, bool vehicle, Vector3 &point) {
    if (vehicle) return VehicleAimPoint((PhysicsVehicle *)target, point);
    auto m_HeadBone = *(Transform **)(target + Class_Pawn_m_HeadBone);
    if (!m_HeadBone) return false;
    point = m_HeadBone->get_position();
    if (Config.Aim.Target == EAimTarget::Chests) point.y -= 0.2f;
    else if (Config.Aim.Target == EAimTarget::Body) point.y -= 0.4f;
    return true;
}

AimTargetRef GetClosestTarget() {
    AimTargetRef result{};
    float MaxDist = std::numeric_limits<float>::infinity();
    auto Gameplay_get_MatchGame = (uintptr_t (*)()) (Class_Gameplay_get_MatchGame);
    auto get_MatchGame = Gameplay_get_MatchGame();
    if (Tools::IsPtrValid((void *) get_MatchGame)) {
        auto Gameplay_get_LocalPawn = (uintptr_t (*)()) (Class_Gameplay_get_LocalPawn);
        auto LocalPawn = Gameplay_get_LocalPawn();
        if (LocalPawn) {
            Vector3 MyPos{0, 0, 0};
            auto local_m_Mesh = *(Transform **) (LocalPawn + Class_Pawn_m_Mesh);
            if (local_m_Mesh) {
                MyPos = local_m_Mesh->get_position();
            }
            auto EnemyPawns = *(List<uintptr_t> **) (get_MatchGame + Class_BaseGame_EnemyPawns);
            if (EnemyPawns) {
                auto Items = EnemyPawns->getItems();
                if (Items) {
                    for (int i = 0; i < EnemyPawns->getSize(); i++) {
                        auto Pawn = Items[i];
                        if (Pawn) {
                            if (!*(bool *) (Pawn + Class_Pawn_m_IsAlive))
                                continue;
                            auto m_Mesh = *(Transform **) (Pawn + Class_Pawn_m_Mesh);
                            if (!m_Mesh)
                                continue;
                            auto RootPos = m_Mesh->get_position();
                            float Distance = Vector3::Distance(MyPos, RootPos);
                            if (Distance < MaxDist) {
                                result.ptr = Pawn;
                                result.vehicle = false;
                                MaxDist = Distance;
                            }
                        }
                    }
                }
            }
            const int localCamp = TargetCamp(LocalPawn);
            const uintptr_t localVehicle = LocalPawnVehicle(LocalPawn);
            ForEachVehicle((BaseGame *)get_MatchGame, [&](PhysicsVehicle *vehicle) {
                if ((uintptr_t)vehicle == localVehicle || !IsEnemyVehicle(vehicle, localCamp)) return;
                Vector3 vehiclePos;
                if (!VehicleAimPoint(vehicle, vehiclePos)) return;
                const float Distance = Vector3::Distance(MyPos, vehiclePos);
                if (Distance < MaxDist) {
                    result.ptr = (uintptr_t)vehicle;
                    result.vehicle = true;
                    MaxDist = Distance;
                }
            });
        }
    }
    return result;
}

bool isInsideFOV(int x, int y) {
    // Cross is the FOV slider value and the radius drawn by Show FOV, so
    // the gate follows the same value; size only remains as the legacy
    // fallback for profiles saved before Cross was persisted. A zero
    // radius keeps the old unbounded behaviour.
    const float rad = Config.Aim.Cross > 0.0f ? Config.Aim.Cross : Config.Aim.size;
    if (!(rad > 0.0f))
        return true;
    const float circle_x = get_width() / 2;
    const float circle_y = get_height() / 2;
    const float dx = x - circle_x;
    const float dy = y - circle_y;
    return dx * dx + dy * dy <= rad * rad;
}

AimTargetRef GetInsideFOVTarget() {
    AimTargetRef result{};
    float MaxDist = std::numeric_limits<float>::infinity();
    auto Gameplay_get_MatchGame = (uintptr_t (*)()) (Class_Gameplay_get_MatchGame);
    auto get_MatchGame = Gameplay_get_MatchGame();
    if (Tools::IsPtrValid((void *) get_MatchGame)) {
        auto Gameplay_get_LocalPawn = (uintptr_t (*)()) (Class_Gameplay_get_LocalPawn);
        auto LocalPawn = Gameplay_get_LocalPawn();
        if (LocalPawn) {
            Vector3 MyPos{0, 0, 0};
            auto local_m_Mesh = *(Transform **) (LocalPawn + Class_Pawn_m_Mesh);
            if (local_m_Mesh) {
                MyPos = local_m_Mesh->get_position();
            }
            auto EnemyPawns = *(List<uintptr_t> **) (get_MatchGame + Class_BaseGame_EnemyPawns);
            if (EnemyPawns) {
                auto Items = EnemyPawns->getItems();
                if (Items) {
                    for (int i = 0; i < EnemyPawns->getSize(); i++) {
                        auto Pawn = Items[i];
                        if (Pawn) {
                            auto isAlive = *(bool*) ((uintptr_t)Pawn + Class_Pawn_m_IsAlive);
                            if (!isAlive)
                                continue;
                            auto m_HeadBone = *(Transform **) (Pawn + Class_Pawn_m_HeadBone);
                            if (!m_HeadBone)
                                continue;
                            auto HeadSc = Camera::get_main()->WorldToScreenPoint(m_HeadBone->get_position());
                            Vector2 v2Middle = Vector2((float) (get_width() / 2), (float) (get_height() / 2));
                            Vector2 v2Loc = Vector2(HeadSc.x, HeadSc.y);
                            if (isInsideFOV((int) HeadSc.x, (int) HeadSc.y)) {
                                float Distance = Vector2::Distance(v2Middle, v2Loc);
                                if (Distance < MaxDist) {
                                    result.ptr = Pawn;
                                    result.vehicle = false;
                                    MaxDist = Distance;
                                }
                            }
                        }
                    }
                }
            }
            const int localCamp = TargetCamp(LocalPawn);
            const uintptr_t localVehicle = LocalPawnVehicle(LocalPawn);
            Camera *mainCamera = Camera::get_main();
            ForEachVehicle((BaseGame *)get_MatchGame, [&](PhysicsVehicle *vehicle) {
                if (!mainCamera || (uintptr_t)vehicle == localVehicle || !IsEnemyVehicle(vehicle, localCamp)) return;
                Vector3 vehiclePos;
                if (!VehicleAimPoint(vehicle, vehiclePos)) return;
                const Vector3 vehicleScreen = mainCamera->WorldToScreenPoint(vehiclePos);
                if (!std::isfinite(vehicleScreen.x) || !std::isfinite(vehicleScreen.y) || vehicleScreen.z <= 0) return;
                if (!isInsideFOV((int)vehicleScreen.x, (int)vehicleScreen.y)) return;
                Vector2 v2Middle((float) (get_width() / 2), (float) (get_height() / 2));
                Vector2 v2Loc = Vector2(vehicleScreen.x, vehicleScreen.y);
                const float Distance = Vector2::Distance(v2Middle, v2Loc);
                if (Distance < MaxDist) {
                    result.ptr = (uintptr_t)vehicle;
                    result.vehicle = true;
                    MaxDist = Distance;
                }
            });
        }
    }
    return result;
}

void DrawAimLine(ImDrawList* draw, int sWidth, int sHeight) {
    AimTargetRef Target{};
    if (Config.Aim.By == EAim::Distance) {
        Target = GetClosestTarget();
    } else if (Config.Aim.By == EAim::Crosshair) {
        Target = GetInsideFOVTarget();
    }
    if (Target.ptr) {
        Vector3 targetPos;
        if (!AimPointForTarget(Target.ptr, Target.vehicle, targetPos)) return;
        auto HeadSc = Camera::get_main()->WorldToScreenPoint(targetPos);
        if (HeadSc.z > 0) {
            ImVec2 center(sWidth / 2, sHeight / 2);
            draw->AddLine(center, ImVec2(HeadSc.x, sHeight - HeadSc.y), ToColor(Config.sColorsESPPLAYER.LinePLAYER), Config.sESPMenuLineScale.lineSize);
        }
    }
}

ImVec2 pushToScreenBorder(ImVec2 Pos, ImVec2 screen, int borders, int offset) {
    float x = Pos.x;
    float y = Pos.y;
    if ((borders & 1) == 1) {
        y = 0 - offset;
    }
    if ((borders & 2) == 2) {
        x = screen.x + offset;
    }
    if ((borders & 4) == 4) {
        y = screen.y + offset;
    }
    if ((borders & 8) == 8) {
        x = 0 - offset;
    }
    return ImVec2(x, y);
}

int isOutsideSafezone(ImVec2 pos, ImVec2 screen) {
    ImVec2 mSafezoneTopLeft(screen.x * 0.04f, screen.y * 0.04f);
    ImVec2 mSafezoneBottomRight(screen.x * 0.96f, screen.y * 0.96f);
    int result = 0;
    if (pos.y < mSafezoneTopLeft.y) {
        result |= 1;
    }
    if (pos.x > mSafezoneBottomRight.x) {
        result |= 2;
    }
    if (pos.y > mSafezoneBottomRight.y) {
        result |= 4;
    }
    if (pos.x < mSafezoneTopLeft.x) {
        result |= 8;
    }
    return result;
}

class FPSCounter {
protected:
    unsigned int m_fps;
    unsigned int m_fpscount;
    long m_fpsinterval;

public:
    FPSCounter() : m_fps(0), m_fpscount(0), m_fpsinterval(0) {
    }

    void update() {
        m_fpscount++;
        if (m_fpsinterval < time(0)) {
            m_fps = m_fpscount;
            m_fpscount = 0;
            m_fpsinterval = time(0) + 1;
        }
    }

    unsigned int get() const {
        return m_fps;
    }
};

FPSCounter fps;

ImColor outlinecolor = IM_COL32(10, 10, 10, 255);

void HandleEnemyInfo(ImDrawList *draw) {
    Vector3 pLocalPawn_rootPos = Vector3::zero();
    Pawn *get_LocalPawn = GamePlay::get_LocalPawn();
    if (get_LocalPawn != nullptr) {
        pLocalPawn_rootPos = get_LocalPawn->get_LastPawnPos();
    }
    
    int enemyBots = 0;
    int enenyEnemies = 0;
    
    BaseGame *get_MatchGame = GamePlay::get_MatchGame();
    if (get_MatchGame != nullptr) {
        List<Pawn *> *EnemyPawns = get_MatchGame->EnemyPawns();
        if (EnemyPawns != nullptr) {
            Pawn **pawns = (Pawn **) EnemyPawns->getItems();
            for (int i = 0; i < EnemyPawns->getSize(); i++) {
                Pawn *pawn = pawns[i];
                if (pawn != nullptr) {
                    Vector3 pEnemyPawn_headPos = pawn->get_HeadPosition();
                    Vector3 pEnemyPawn_rootPos = pawn->get_LastPawnPos();
                    
                    bool isBot = *(bool*)((uintptr_t)pawn + api24);
                    if (isBot) {
                        enemyBots++;
                    } else {
                        enenyEnemies++;
                    }
                    
                    bool isAlive = *(bool*)((uintptr_t)pawn + api25);
                    if (isAlive) {
                        enemyBots++;
                    } else {
                        enenyEnemies++;
                    }
                    
                    auto mainCamera = Camera::get_main();
                    if (mainCamera) {
                        Vector3 HeadSc = Camera::WorldToScreenPoint(mainCamera, pEnemyPawn_headPos);
                        Vector3 RootSc = Camera::WorldToScreenPoint(mainCamera, pEnemyPawn_rootPos);
                        
                        AttackableTargetInfo *m_AttackableInfo = pawn->m_AttackableInfo();
                        if (m_AttackableInfo != nullptr) {
                            bool isBot = false;
                            try {
                                isBot = *(bool*)((uintptr_t)pawn + api24);
                            } catch (...) {
                                isBot = true;
                            }
                            
                            bool isAlive = false;
                            try {
                                isAlive = *(bool*)((uintptr_t)pawn + api25);
                            } catch (...) {
                                isAlive = true;
                            }
                            
                            if (Tools::IsPtrValid(pawn) && Tools::IsPtrValid(pawn->get_PlayerName())) {
                                std::string playerName = pawn->get_PlayerName()->CString();
                                
                                auto textSize = ImGui::CalcTextSize(playerName.c_str(), 0, 18.0f);
                                float namelength = 14.0f;
                                if (playerName.length() <= 13) {
                                    namelength = 14.f;
                                } else if (playerName.length() <= 17) {
                                    namelength = 12.f;
                                } else if (playerName.length() <= 20) {
                                    namelength = 11.f;
                                } else if (playerName.length() <= 25) {
                                    namelength = 10.5f;
                                } else {
                                    namelength = 10.f;
                                }
                                
                                if (HeadSc.z < 0) continue;
                                DrawTextWithBorder1(draw, playerName, {HeadSc.x - 43.0f, glHeight - HeadSc.y - 28.0f}, IM_COL32(255, 255, 255, 255), outlinecolor, 18.0f);
                                
                            }
                        }
                    }
                }
            }
        }
    }
}

static inline void DrawBoxEnemy(ImDrawList *draw, ImVec2 X, ImVec2 Y, float thicc, int color) {
    draw->AddLine({X.x, X.y}, {Y.x, Y.y}, color, thicc);
}

static inline void DrawEspBoxOutline(ImDrawList *draw, float x, float y, float w, float h, ImU32 color, float thickness) {
    draw->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), color, 0.0f, 0, thickness);
}

static inline void DrawEspBoxFilled(ImDrawList *draw, float x, float y, float w, float h, ImU32 color, float thickness) {
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(color);
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.16f)));
    draw->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), color, 0.0f, 0, thickness);
}

static inline void DrawEspBoxCorner(ImDrawList *draw, float x, float y, float w, float h, ImU32 color, float thickness) {
    float iw = w / 4.0f;
    float ih = h / 4.0f;
    draw->AddLine(ImVec2(x, y), ImVec2(x + iw, y), color, thickness);
    draw->AddLine(ImVec2(x + w - iw, y), ImVec2(x + w, y), color, thickness);
    draw->AddLine(ImVec2(x, y), ImVec2(x, y + ih), color, thickness);
    draw->AddLine(ImVec2(x + w - 1.0f, y), ImVec2(x + w - 1.0f, y + ih), color, thickness);
    draw->AddLine(ImVec2(x, y + h), ImVec2(x + iw, y + h), color, thickness);
    draw->AddLine(ImVec2(x + w - iw, y + h), ImVec2(x + w, y + h), color, thickness);
    draw->AddLine(ImVec2(x, y + h - ih), ImVec2(x, y + h), color, thickness);
    draw->AddLine(ImVec2(x + w - 1.0f, y + h - ih), ImVec2(x + w - 1.0f, y + h), color, thickness);
}

static inline void DrawEspVerticalHealthBar(ImDrawList *draw, float x, float y, float h, int curHP, int maxHP) {
    if (maxHP <= 0) return;
    float ratio = ImClamp(curHP / (float)maxHP, 0.0f, 1.0f);
    int r = (int)std::min(510.0f * (1.0f - ratio), 255.0f);
    int g = (int)std::min(510.0f * ratio, 255.0f);
    ImU32 hpColor = IM_COL32(r, g, 0, 255);
    const float barW = 4.0f;
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + barW, y + h), IM_COL32(0, 0, 0, 120));
    draw->AddRect(ImVec2(x, y), ImVec2(x + barW, y + h), IM_COL32(0, 0, 0, 220), 0.0f, 0, 1.0f);
    draw->AddRectFilled(ImVec2(x, y + h * (1.0f - ratio)), ImVec2(x + barW, y + h), hpColor);
}

static inline void DrawEsp3DBox(ImDrawList *draw, Vector3 rootPos, int glHeight, ImU32 color, float thickness) {
    Camera* mainCamera = Camera::get_main();
    if (!mainCamera) return;

    Vector3 minBounds(-0.5f, 0.0f, -0.5f);
    Vector3 maxBounds(0.5f, 1.8f, 0.5f);
    Vector3 corners[8] = {
        rootPos + Vector3(minBounds.x, minBounds.y, minBounds.z),
        rootPos + Vector3(maxBounds.x, minBounds.y, minBounds.z),
        rootPos + Vector3(maxBounds.x, maxBounds.y, minBounds.z),
        rootPos + Vector3(minBounds.x, maxBounds.y, minBounds.z),
        rootPos + Vector3(minBounds.x, minBounds.y, maxBounds.z),
        rootPos + Vector3(maxBounds.x, minBounds.y, maxBounds.z),
        rootPos + Vector3(maxBounds.x, maxBounds.y, maxBounds.z),
        rootPos + Vector3(minBounds.x, maxBounds.y, maxBounds.z)
    };

    Vector3 screenCorners[8];
    for (int i = 0; i < 8; ++i) {
        screenCorners[i] = Camera::WorldToScreenPoint(mainCamera, corners[i]);
        if (screenCorners[i].z <= 0.0f) return;
        screenCorners[i].y = glHeight - screenCorners[i].y;
    }

    auto Draw3DLine = [&](int a, int b) {
        draw->AddLine(ImVec2(screenCorners[a].x, screenCorners[a].y), ImVec2(screenCorners[b].x, screenCorners[b].y), color, thickness);
    };

    Draw3DLine(0, 1); Draw3DLine(1, 5); Draw3DLine(5, 4); Draw3DLine(4, 0);
    Draw3DLine(3, 2); Draw3DLine(2, 6); Draw3DLine(6, 7); Draw3DLine(7, 3);
    Draw3DLine(0, 3); Draw3DLine(1, 2); Draw3DLine(4, 7); Draw3DLine(5, 6);
}

static inline void DrawEspCylinder(ImDrawList* draw, Vector3 rootPos, int glHeight, ImU32 color) {
    Camera* mainCamera = Camera::get_main();
    if (!mainCamera) return;

    ImVec4 c = ImGui::ColorConvertU32ToFloat4(color);
    ImU32 edgeColor = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.72f));
    ImU32 fillColor = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.18f));
    const float height = 1.8f;
    const float radius = 0.6f;
    const int segments = 40;

    auto Project = [&](Vector3 world) -> ImVec2 {
        Vector3 screen = Camera::WorldToScreenPoint(mainCamera, world);
        if (screen.z <= 0.01f) return ImVec2(-9999.0f, -9999.0f);
        return ImVec2(screen.x, glHeight - screen.y);
    };

    std::array<ImVec2, segments> bottom;
    std::array<ImVec2, segments> top;
    for (int i = 0; i < segments; ++i) {
        float angle = (2.0f * IM_PI * i) / segments;
        float dx = cosf(angle) * radius;
        float dz = sinf(angle) * radius;
        ImVec2 b = Project(rootPos + Vector3(dx, 0.0f, dz));
        ImVec2 t = Project(rootPos + Vector3(dx, height, dz));
        if (b.x < 0.0f || t.x < 0.0f) return;
        bottom[i] = b;
        top[i] = t;
    }

    for (int i = 0; i < segments; ++i) {
        int next = (i + 1) % segments;
        ImVec2 quad[4] = { bottom[i], bottom[next], top[next], top[i] };
        draw->AddConvexPolyFilled(quad, 4, fillColor);
        draw->AddLine(bottom[i], bottom[next], edgeColor, 1.8f);
        draw->AddLine(top[i], top[next], edgeColor, 1.8f);
        draw->AddLine(bottom[i], top[i], edgeColor, 1.0f);
    }
}

static inline void DrawEspSignal(ImDrawList* draw, Vector3 rootPos, int glHeight, ImU32 color) {
    Camera* mainCamera = Camera::get_main();
    if (!mainCamera) return;

    ImVec4 c = ImGui::ColorConvertU32ToFloat4(color);
    ImU32 outerColor = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.65f));
    ImU32 fillColor = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.10f));
    const int segments = 56;
    const float groundY = rootPos.y + 0.03f;

    auto BuildRing = [&](float radius, std::array<ImVec2, segments>& out) -> bool {
        for (int i = 0; i < segments; ++i) {
            float angle = (2.0f * IM_PI * i) / segments;
            Vector3 world(rootPos.x + cosf(angle) * radius, groundY, rootPos.z + sinf(angle) * radius);
            Vector3 screen = Camera::WorldToScreenPoint(mainCamera, world);
            if (screen.z <= 0.01f) return false;
            out[i] = ImVec2(screen.x, glHeight - screen.y);
        }
        return true;
    };

    std::array<ImVec2, segments> outerRing;
    std::array<ImVec2, segments> innerRing;
    if (!BuildRing(1.2f, outerRing)) return;
    const bool innerVisible = BuildRing(0.7f, innerRing);

    draw->AddConvexPolyFilled(outerRing.data(), (int)outerRing.size(), fillColor);
    draw->AddPolyline(outerRing.data(), (int)outerRing.size(), outerColor, true, 2.2f);
    if (innerVisible) {
        draw->AddPolyline(innerRing.data(), (int)innerRing.size(), outerColor, true, 1.6f);
    }
}

static inline void TeleportToEnemy() {
    if (!Config.TeleportEnemy) return;
    
    BaseGame *get_MatchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(get_MatchGame)) return;
    
    Pawn *get_LocalPawn = GamePlay::get_LocalPawn();
    if (!Tools::IsPtrValid(get_LocalPawn)) return;
    
    Vector3 localPos = get_LocalPawn->get_LastPawnPos();
    
    List<Pawn *> *EnemyPawns = get_MatchGame->EnemyPawns();
    if (!Tools::IsPtrValid(EnemyPawns) || !EnemyPawns->getSize()) return;
    
    Pawn *closestEnemy = nullptr;
    float minDistance = 100.0f;
    
    Pawn **pawns = (Pawn **)EnemyPawns->getItems();
    for (int i = 0; i < EnemyPawns->getSize(); i++) {
        Pawn *pawn = pawns[i];
        if (!Tools::IsPtrValid(pawn)) continue;
        
        bool isAlive = *(bool *)((uintptr_t)pawn + Class_Pawn_m_IsAlive);
        if (!isAlive) continue;
        
        Vector3 enemyPos = pawn->get_LastPawnPos();
        float distance = Vector3::Distance(localPos, enemyPos) / 70.0f;
        
        if (distance < minDistance) {
            minDistance = distance;
            closestEnemy = pawn;
        }
    }
    
    if (closestEnemy) {
        Vector3 targetPos = closestEnemy->get_LastPawnPos();
        
        Vector3 direction = localPos - targetPos;
        direction.y = 0;
        direction = direction.Normalize();
        
        Vector3 teleportPos = targetPos + (direction * 1.5f);
        
        Transform *localTransform = get_LocalPawn->get_transform();
        if (Tools::IsPtrValid(localTransform)) {
            auto _Transform_set_position = (void (*)(Transform *, Vector3))(Class_Transform_set_position);
            if (_Transform_set_position) {
                _Transform_set_position(localTransform, teleportPos);
            }
        }
    }
}

static inline void DrawVehicleESP(ImDrawList *draw, int sWidth, int sHeight) {
    if (!Config.ESPMenu.Vehicle) return;
    
    BaseGame *get_MatchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(get_MatchGame)) return;
    
    Pawn *get_LocalPawn = GamePlay::get_LocalPawn();
    Vector3 pLocalPawn_rootPos = Vector3::zero();
    if (Tools::IsPtrValid(get_LocalPawn)) {
        pLocalPawn_rootPos = get_LocalPawn->get_LastPawnPos();
    }
    
    List<PhysicsVehicle *> **m_AllVehicles_ptr = reinterpret_cast<List<PhysicsVehicle *> **>((uintptr_t)get_MatchGame + Class_BaseGame__m_AllVehicles);
    if (!Tools::IsPtrValid(m_AllVehicles_ptr)) return;
    
    List<PhysicsVehicle *> *m_AllVehicles = *m_AllVehicles_ptr;
    if (!Tools::IsPtrValid(m_AllVehicles)) return;
    const int vehicleCount = m_AllVehicles->getSize();
    if (vehicleCount <= 0 || vehicleCount > 1024 || !Tools::IsPtrValid(m_AllVehicles->items)) return;
    if (m_AllVehicles->items->getLength() < vehicleCount) return;
    auto mainCamera = Camera::get_main();
    if (!mainCamera) return;
    PhysicsVehicle **vehicles = (PhysicsVehicle **)m_AllVehicles->getItems();
    if (!Tools::IsPtrValid(vehicles)) return;
    
    for (int i = 0; i < vehicleCount; i++) {
        PhysicsVehicle *vehicle = vehicles[i];
        if (!Tools::IsPtrValid(vehicle)) continue;
        
        Transform *vehicleTransform = vehicle->get_transform();
        if (!Tools::IsPtrValid(vehicleTransform)) continue;
        
        Vector3 vehiclePos = vehicleTransform->get_position();
        
        if (!std::isfinite(vehiclePos.x) || !std::isfinite(vehiclePos.y) || !std::isfinite(vehiclePos.z)) continue;
        Vector3 screenPos = Camera::WorldToScreenPoint(mainCamera, vehiclePos);
        if (!std::isfinite(screenPos.x) || !std::isfinite(screenPos.y) || !std::isfinite(screenPos.z) ||
            screenPos.z <= 0 || screenPos.x < -100 || screenPos.x > sWidth + 100 ||
            screenPos.y < -100 || screenPos.y > sHeight + 100) continue;
        
        EVehicleType vType = vehicle->vehicleType();
        std::string vehicleName = EVehicleToString(vType);
        
        if (vehicleName.empty()) continue;
        
        float distance = Vector3::Distance(pLocalPawn_rootPos, vehiclePos);
        
        std::string displayText = vehicleName + " [" + std::to_string((int)distance) + "M]";
        
        ImVec2 textSize = ImGui::CalcTextSize(displayText.c_str());
        float textX = screenPos.x - (textSize.x / 2.0f);
        float textY = sHeight - screenPos.y;
        
        draw->AddText(NULL, 15.0f, ImVec2(textX - 1, textY - 1), IM_COL32(0, 0, 0, 255), displayText.c_str());
        draw->AddText(NULL, 15.0f, ImVec2(textX + 1, textY - 1), IM_COL32(0, 0, 0, 255), displayText.c_str());
        draw->AddText(NULL, 15.0f, ImVec2(textX - 1, textY + 1), IM_COL32(0, 0, 0, 255), displayText.c_str());
        draw->AddText(NULL, 15.0f, ImVec2(textX + 1, textY + 1), IM_COL32(0, 0, 0, 255), displayText.c_str());
        draw->AddText(NULL, 15.0f, ImVec2(textX, textY), IM_COL32(255, 255, 255, 255), displayText.c_str());
        
        if (Config.ESPMenu.VehicleHealth) {
            float curHP = vehicle->get_Health();
            
            if (curHP > 0) {
                float maxHP = 100.0f;
                float healthPercent = std::min((curHP / maxHP) * 100.0f, 100.0f);
                
                long healthColor = IM_COL32(
                    std::min(510 * (100 - healthPercent) / 100, 255.0f),
                    std::min(510 * healthPercent / 100, 255.0f),
                    0,
                    255
                );
                
                float barWidth = 60.0f;
                float barHeight = 6.0f;
                float barX = screenPos.x - (barWidth / 2.0f);
                float barY = textY + 18.0f;
                
                draw->AddRectFilled(
                    ImVec2(barX, barY),
                    ImVec2(barX + barWidth, barY + barHeight),
                    IM_COL32(30, 30, 30, 200)
                );
                
                draw->AddRectFilled(
                    ImVec2(barX, barY),
                    ImVec2(barX + (barWidth * healthPercent / 100.0f), barY + barHeight),
                    healthColor
                );
                
                draw->AddRect(
                    ImVec2(barX, barY),
                    ImVec2(barX + barWidth, barY + barHeight),
                    IM_COL32(0, 0, 0, 255),
                    0.0f,
                    0,
                    1.0f
                );
                
                std::string healthText = std::to_string((int)curHP) + "%";
                ImVec2 hpTextSize = ImGui::CalcTextSize(healthText.c_str());
                float hpTextX = screenPos.x - (hpTextSize.x / 2.0f);
                float hpTextY = barY + 8.0f;
                
                draw->AddText(NULL, 12.0f, ImVec2(hpTextX - 1, hpTextY - 1), IM_COL32(0, 0, 0, 255), healthText.c_str());
                draw->AddText(NULL, 12.0f, ImVec2(hpTextX + 1, hpTextY - 1), IM_COL32(0, 0, 0, 255), healthText.c_str());
                draw->AddText(NULL, 12.0f, ImVec2(hpTextX - 1, hpTextY + 1), IM_COL32(0, 0, 0, 255), healthText.c_str());
                draw->AddText(NULL, 12.0f, ImVec2(hpTextX + 1, hpTextY + 1), IM_COL32(0, 0, 0, 255), healthText.c_str());
                draw->AddText(NULL, 12.0f, ImVec2(hpTextX, hpTextY), IM_COL32(255, 255, 255, 255), healthText.c_str());
            }
        }
    }
}

static bool AimTriggerReady(uintptr_t localPawn) {
    if (Config.Aim.Trigger == EAimTrigger::None) return true;
    if (Config.Aim.Trigger == EAimTrigger::Shooting) {
        auto isFiring = (bool(*)(uintptr_t))(Class_Pawn_get_IsFiring);
        return isFiring && isFiring(localPawn);
    }
    auto isAiming = (bool(*)(uintptr_t))(Class_Pawn_IsAiming);
    return isAiming && isAiming(localPawn);
}

static bool AimTurnTo(uintptr_t localPawn, const Vector3& point) {
    auto setAimRotation = (void (*)(uintptr_t, Quaternion))(Class_Pawn_set_AimRotation);
    if (!setAimRotation) return false;
    auto main = Camera::get_main();
    if (!main) return false;
    auto mainView = ((Component *) main)->get_transform();
    if (!mainView) return false;
    setAimRotation(localPawn, Quaternion::LookRotation(point - mainView->get_position(), Vector3::Up()));
    return true;
}

enum class AimWeaponCategory { Standard, Shotgun, Launcher };

// Silent Aim weapon filter: All bends every category, the *Only modes bend
// just that family. Aimbot 360 turning is not filtered.
static bool SilentAimAllowsCategory(AimWeaponCategory category) {
    switch (Config.Aim.SilentAimWeaponFilter) {
        case SilentAimShotgunsOnly: return category == AimWeaponCategory::Shotgun;
        case SilentAimLaunchersOnly: return category == AimWeaponCategory::Launcher;
        default: return true;
    }
}

static bool ResolveAimTarget(uintptr_t& localPawn, uintptr_t& target, Vector3& targetPos,
                             bool* targetIsVehicle = nullptr, bool requireTrigger = true) {
    auto get_MatchGame = ((uintptr_t(*)())(Class_Gameplay_get_MatchGame))();
    if (!Tools::IsPtrValid((void*)get_MatchGame)) return false;

    localPawn = ((uintptr_t(*)())(Class_Gameplay_get_LocalPawn))();
    if (!localPawn) return false;

    if (requireTrigger && !AimTriggerReady(localPawn)) return false;

    const AimTargetRef ref = (Config.Aim.By == EAim::Distance) ? GetClosestTarget() : GetInsideFOVTarget();
    if (!ref.ptr) return false;
    if (!AimPointForTarget(ref.ptr, ref.vehicle, targetPos)) return false;
    target = ref.ptr;
    if (targetIsVehicle) *targetIsVehicle = ref.vehicle;
    return true;
}

// Jackal Silent Aim: bends the Jackal fighter jet's weapons while the local
// pawn pilots it. It works without Silent Aim, ignores the Silent Aim weapon
// filter, and skips the Pawn firing/scoping trigger because vehicle guns do
// not set the Pawn firing state.
template<typename ThisType, typename... Args>
void WeaponHandlerByAstral(ThisType thiz, Vector3 startPos, Vector3& dir, AimWeaponCategory category, Args... args) {
    const uintptr_t currentLocalPawn = ((uintptr_t(*)())(Class_Gameplay_get_LocalPawn))();
    const bool jackal = Config.Aim.JackalSilentAim && LocalPawnInJackal(currentLocalPawn);
    const bool bend = (Config.Aim.AimSilent && SilentAimAllowsCategory(category)) || jackal;
    const bool turn = Config.Aim.Aimbot360;
    if (!bend && !turn) return;

    uintptr_t LocalPawn = 0;
    uintptr_t target = 0;
    Vector3 targetPos;
    if (!ResolveAimTarget(LocalPawn, target, targetPos, nullptr, !jackal)) return;

    auto main = Camera::get_main();
    if (!main) return;
    auto mainView = ((Component *) main)->get_transform();
    if (!mainView) return;

    if (turn) AimTurnTo(LocalPawn, targetPos);
    if (bend) dir = targetPos - mainView->get_position();
}

void DrawESP(ImDrawList *draw, int sWidth, int sHeight, float density) {
    totalBots = totalEnemies = 0;
    ApplySpeedhack();
    const bool featuresAllowed = license::Allows(license::Capability::Features);
    UpdateThrowableTracking(featuresAllowed && Config.ESPMenu.GrenadeWarn);
    if (!featuresAllowed) return;
    ApplyNoGravityRuntime();

    const bool pawnDetails = Config.ESPMenu.isPlayerLine || Config.ESPMenu.Box || Config.ESPMenu.Skeleton ||
        Config.ESPMenu.Health || Config.ESPMenu.Name || Config.ESPMenu.Distance || Config.ESPMenu.Alert ||
        Config.ESPMenu.BRClass || Config.ESPMenu.Armor || Config.ESPMenu.EspStyle != EspStyleTarget::EspStyleNone;
    const bool pawnOverlay = pawnDetails || Config.ESPMenu.Count;
    if (!pawnOverlay && !Config.ESPMenu.GrenadeWarn && !Config.ESPMenu.ShowFov &&
        !Config.ESPMenu.Aimline && !Config.ESPMenu.Vehicle && !Config.ESPMenu.WeaponItem &&
        !Config.ESPMenu.Airdrop && !Config.ESPMenu.Arsenal && !Config.ESPMenu.Chest) return;

    Tools::PointerReadFrame pointerFrame(Tools::pointerPages);
    npc_perf::FrameScope cameraFrame(Camera::FrameCache());
    BaseGame *get_MatchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(get_MatchGame)) return;


    Vector3 pLocalPawn_rootPos = Vector3::zero();
    Pawn *get_LocalPawn = GamePlay::get_LocalPawn();
    if (Tools::IsPtrValid(get_LocalPawn)) {
        pLocalPawn_rootPos = get_LocalPawn->get_LastPawnPos();
    }
    
    DrawThrowableAlert(draw, sWidth, sHeight, pLocalPawn_rootPos);

    if (Config.ESPMenu.ShowFov) {
        ImVec2 center(get_width() / 2, get_height() / 2);
        float radius = Config.Aim.Cross;

        static float rotation = 0.0f;
        rotation += 0.02f;
        if (rotation > 2 * 3.14159f) rotation -= 2 * 3.14159f;

        int segments = 60;
        float angleStep = (2 * 3.14159f) / segments;
        float fovThickness = 3.0f;

        for (int i = 0; i < segments; i++) {
            float angle1 = i * angleStep + rotation;
            float angle2 = (i + 1) * angleStep + rotation;

            ImVec2 p1(center.x + cosf(angle1) * radius, center.y + sinf(angle1) * radius);
            ImVec2 p2(center.x + cosf(angle2) * radius, center.y + sinf(angle2) * radius);

            float hue = (float)i / segments;
            int r2, g2, b2;
            if (hue < 0.166f) {
                r2 = 255; g2 = (int)(255 * (hue * 6)); b2 = 0;
            } else if (hue < 0.333f) {
                r2 = (int)(255 * (1 - (hue - 0.166f) * 6)); g2 = 255; b2 = 0;
            } else if (hue < 0.5f) {
                r2 = 0; g2 = 255; b2 = (int)(255 * ((hue - 0.333f) * 6));
            } else if (hue < 0.666f) {
                r2 = 0; g2 = (int)(255 * (1 - (hue - 0.5f) * 6)); b2 = 255;
            } else if (hue < 0.833f) {
                r2 = (int)(255 * ((hue - 0.666f) * 6)); g2 = 0; b2 = 255;
            } else {
                r2 = 255; g2 = 0; b2 = (int)(255 * (1 - (hue - 0.833f) * 6));
            }

            draw->AddLine(p1, p2, IM_COL32(r2, g2, b2, 255), fovThickness);
        }
    }

    if (Config.ESPMenu.Aimline) DrawAimLine(draw, sWidth, sHeight);
    if (Config.ESPMenu.Vehicle) DrawVehicleESP(draw, sWidth, sHeight);
    if (Config.ESPMenu.WeaponItem) DrawWeaponItemESP(draw, sWidth, sHeight);
    if (Config.ESPMenu.Airdrop || Config.ESPMenu.Arsenal || Config.ESPMenu.Chest)
        DrawContainerESP(draw, sWidth, sHeight);

    if (!pawnOverlay) return;
    List<Pawn *> *EnemyPawns = get_MatchGame->EnemyPawns();
    if (!Tools::IsPtrValid(EnemyPawns)) return;
    const int pawnCount = EnemyPawns->getSize();
    if (pawnCount < 0 || pawnCount > 512) return;
    Pawn **pawns = nullptr;
    if (pawnCount > 0) {
        if (!Tools::IsPtrValid(EnemyPawns->items)) return;
        const int pawnCapacity = EnemyPawns->items->getLength();
        if (pawnCapacity < pawnCount || pawnCapacity > 4096) return;
        pawns = (Pawn **)EnemyPawns->getItems();
        if (!Tools::IsPtrValid(pawns)) return;
    }
    Camera *mainCamera = pawnDetails && pawnCount > 0 ? Camera::get_main() : nullptr;
    if (pawnDetails && pawnCount > 0 && !mainCamera) return;
    for (int i = 0; i < pawnCount; i++) {
        Pawn *pawn = pawns[i];
        if (!Tools::IsPtrValid(pawn)) continue;

        if (!pawn->m_IsAlive()) continue;
        const bool isBot = pawn->m_IsBot();
        if (isBot) ++totalBots; else ++totalEnemies;
        if (!pawnDetails) continue;
        auto m_HeadBone = *(Transform **)(pawn + Class_Pawn_m_HeadBone);
        auto m_Mesh = *(Transform **)(pawn + Class_Pawn_m_Mesh);
        if (!Tools::IsPtrValid(m_HeadBone) || !Tools::IsPtrValid(m_Mesh)) continue;

        ImU32 lineColor, boxColor;
        float lineThickness, boxThickness;

        if (isBot) {
            lineColor = boxColor = ToColor(Config.sColorsESPBOT.LineBOT);
            lineThickness = boxThickness = Config.Bline;
        } else {
            lineColor = boxColor = ToColor(Config.sColorsESPPLAYER.LinePLAYER);
            lineThickness = boxThickness = Config.Pline;
        }

        Vector3 pEnemyPawn_headPos = pawn->get_HeadPosition();
        Vector3 pEnemyPawn_rootPos = pawn->get_LastPawnPos();

        if (!std::isfinite(pEnemyPawn_headPos.x) || !std::isfinite(pEnemyPawn_headPos.y) ||
            !std::isfinite(pEnemyPawn_headPos.z) || !std::isfinite(pEnemyPawn_rootPos.x) ||
            !std::isfinite(pEnemyPawn_rootPos.y) || !std::isfinite(pEnemyPawn_rootPos.z)) continue;
        Vector3 HeadSc = Camera::WorldToScreenPoint(mainCamera, pEnemyPawn_headPos);
        Vector3 RootSc = Camera::WorldToScreenPoint(mainCamera, pEnemyPawn_rootPos);

        float distanceToMe = Vector3::Distance(pLocalPawn_rootPos, pEnemyPawn_rootPos);
        if (!std::isfinite(HeadSc.x) || !std::isfinite(HeadSc.y) || !std::isfinite(HeadSc.z) ||
            !std::isfinite(RootSc.x) || !std::isfinite(RootSc.y) || !std::isfinite(RootSc.z) ||
            !std::isfinite(distanceToMe)) continue;

        if (HeadSc.z > 0) {
            float boxHeight = std::abs(HeadSc.y - RootSc.y);
            float boxWidth = boxHeight * 0.65f;

            if (boxHeight < 5.0f || boxHeight > sHeight * 0.85f) continue;
            if (boxWidth < 2.0f) continue;

            Rect PlayerRect(HeadSc.x - (boxWidth / 2), sHeight - HeadSc.y, boxWidth, boxHeight);

            int CurHP = 0;
            int MaxHP = 0;
            if (Config.ESPMenu.Health) {
                const auto m_AttackableInfo = *(uintptr_t *)(pawn + Class_AttackableTarget_m_AttackableInfo);
                if (Tools::IsPtrValid((void *)m_AttackableInfo)) {
                    CurHP = (int)*(float *)(m_AttackableInfo + Class_AttackableTarget_m_Health);
                    MaxHP = (int)*(float *)(m_AttackableInfo + Class_AttackableTarget_m_MaxHealth);
                }
            }



            if (HeadSc.z > 0) {
                if (Config.ESPMenu.Alert) {
                    Vector3 angle = Vector3();
                    Vector3 forward = Vector3((float)(sWidth / 2) - HeadSc.x, (float)(sHeight / 2) - (sHeight - HeadSc.y), 0.0f);
                    VectorAnglesRadar(forward, angle);
                    const auto angle_yaw_rad = DEG2RAD(angle.y + 180.f);
                    const auto new_point_x = (sWidth / 2) + (55) / 2 * 8 * cosf(angle_yaw_rad);
                    const auto new_point_y = (sHeight / 2) + (55) / 2 * 8 * sinf(angle_yaw_rad);
                    std::array<Vector3, 3> points{
                        Vector3(new_point_x - ((90) / 4 + 3.5f) / 2, new_point_y - ((55) / 4 + 3.5f) / 2, 0.f),
                        Vector3(new_point_x + ((90) / 4 + 3.5f) / 4, new_point_y, 0.f),
                        Vector3(new_point_x - ((90) / 4 + 3.5f) / 2, new_point_y + ((55) / 4 + 3.5f) / 2, 0.f)
                    };
                    std::string strDistance;
                    auto textSize = ImGui::CalcTextSize(strDistance.c_str(), 0, ((float)density / 20.0f));
                    strDistance += std::to_string((int)distanceToMe) + "m";
                    draw->AddText(NULL, ((float)density / 20.0f), {new_point_x - (textSize.x / 2), new_point_y + 7.f}, IM_COL32(255, 255, 255, 255), strDistance.c_str());
                    RotateTriangle(points, angle.y + 180.f);
                    if (isBot) {
                        draw->AddTriangle(ImVec2(points.at(0).x, points.at(0).y), ImVec2(points.at(1).x, points.at(1).y), ImVec2(points.at(2).x, points.at(2).y), IM_COL32(0, 255, 0, 255), 1.5f);
                        draw->AddTriangleFilled(ImVec2(points.at(0).x, points.at(0).y), ImVec2(points.at(1).x, points.at(1).y), ImVec2(points.at(2).x, points.at(2).y), IM_COL32(0, 255, 0, 255));
                    } else {
                        draw->AddTriangle(ImVec2(points.at(0).x, points.at(0).y), ImVec2(points.at(1).x, points.at(1).y), ImVec2(points.at(2).x, points.at(2).y), IM_COL32(255, 0, 0, 255), 1.5f);
                        draw->AddTriangleFilled(ImVec2(points.at(0).x, points.at(0).y), ImVec2(points.at(1).x, points.at(1).y), ImVec2(points.at(2).x, points.at(2).y), IM_COL32(255, 0, 0, 255));
                    }
                }
        
                if (Config.ESPMenu.isPlayerLine && Config.ESPMenu.Target == LineTarget::Top) {
                    draw->AddLine(ImVec2(sWidth / 2, 80), ImVec2(HeadSc.x, sHeight - HeadSc.y), lineColor, lineThickness);
                }

                if (Config.ESPMenu.isPlayerLine && Config.ESPMenu.Target == LineTarget::Center) {
                    draw->AddLine(ImVec2(sWidth / 2, sHeight / 2), ImVec2(HeadSc.x, sHeight - HeadSc.y), lineColor, lineThickness);
                }

                if (Config.ESPMenu.isPlayerLine && Config.ESPMenu.Target == LineTarget::Bottom) {
                    draw->AddLine(ImVec2(sWidth / 2, sHeight), ImVec2(HeadSc.x, sHeight - RootSc.y), lineColor, lineThickness);
                }

                if (Config.ESPMenu.Skeleton) {
                    AddSkeletonToDrawESP(draw, pawn, isBot, sHeight);
                }
                
                if ((Config.ESPMenu.Name || (Config.ESPMenu.Health && Config.ESPMenu.HealthPosition == EspHealthPosition::HealthTop)) && distanceToMe <= 300.0f) {
                    float scaleFactor = 1.0f;
                    if (distanceToMe >= 19.0f) {
                        scaleFactor = 1.3f;
                    } else if (distanceToMe >= 17.0f) {
                        scaleFactor = 1.2f;
                    } else if (distanceToMe >= 15.0f) {
                        scaleFactor = 1.1f;
                    }                     
                    
                    float infoContainerWidth = boxWidth * 1.6f * scaleFactor;
                    float infoContainerX = HeadSc.x - (infoContainerWidth / 2);
                    float infoCurrentY = sHeight - HeadSc.y - (50.0f * scaleFactor);
                    float fontSize = 18.0f * scaleFactor;
                    float infoTotalHeight = 0.0f;
                    if (Config.ESPMenu.Name) infoTotalHeight += 24.0f * scaleFactor;
                    if (Config.ESPMenu.Health && Config.ESPMenu.HealthPosition == EspHealthPosition::HealthTop) infoTotalHeight += 10.0f * scaleFactor;

                    draw->AddRectFilled(ImVec2(infoContainerX, infoCurrentY), ImVec2(infoContainerX + infoContainerWidth, infoCurrentY + infoTotalHeight), IM_COL32(0, 0, 0, 120));
                    
                    if (Config.ESPMenu.Name) {
                        std::string displayText;
                        if (isBot) {
                            displayText = "BOT";
                        } else {
                            String *playerName = pawn->get_PlayerName();
                            if (Tools::IsPtrValid(playerName)) displayText = playerName->CString();
                        }
                        ImVec2 infoTextSize = ImGui::CalcTextSize(displayText.c_str());
                        infoTextSize.x *= (fontSize / ImGui::GetFontSize());
                        float infoTextX = infoContainerX + (infoContainerWidth - infoTextSize.x) / 2;
                        draw->AddText(nullptr, fontSize, ImVec2(infoTextX, infoCurrentY + 3.0f * scaleFactor), IM_COL32(255, 255, 255, 255), displayText.c_str());
                        infoCurrentY += 24.0f * scaleFactor;
                    }
                    
                    if (Config.ESPMenu.Health && Config.ESPMenu.HealthPosition == EspHealthPosition::HealthTop && MaxHP > 0) {
                        float hpRatio = ImClamp((float)CurHP / (float)MaxHP, 0.0f, 1.0f);
                        long curHP_Color = IM_COL32(std::min((int)(510.0f * (1.0f - hpRatio)), 255), std::min((int)(510.0f * hpRatio), 255), 0, 255);
                        float infoHealthBarHeight = 7.0f * scaleFactor;
                        float infoHealthBarPadding = 5.0f * scaleFactor;
                        float infoHealthBarX = infoContainerX + infoHealthBarPadding;
                        float infoHealthBarWidth = infoContainerWidth - (infoHealthBarPadding * 2);
                        draw->AddRectFilled(ImVec2(infoHealthBarX, infoCurrentY), ImVec2(infoHealthBarX + infoHealthBarWidth, infoCurrentY + infoHealthBarHeight), IM_COL32(0, 0, 0, 120));
                        draw->AddRectFilled(ImVec2(infoHealthBarX, infoCurrentY), ImVec2(infoHealthBarX + infoHealthBarWidth * hpRatio, infoCurrentY + infoHealthBarHeight), curHP_Color);
                        draw->AddRect(ImVec2(infoHealthBarX, infoCurrentY), ImVec2(infoHealthBarX + infoHealthBarWidth, infoCurrentY + infoHealthBarHeight), IM_COL32(0, 0, 0, 255), 0.0f, 0, 1.0f);
                    }
                }
                                                   
                DrawBRClassEsp(draw, pawn, HeadSc.x, sHeight - HeadSc.y, boxWidth, distanceToMe);
                
                if (Config.ESPMenu.Health && Config.ESPMenu.HealthPosition == EspHealthPosition::HealthSide) {
                    float barX = std::max(PlayerRect.x - 8.0f, 2.0f);
                    DrawEspVerticalHealthBar(draw, barX, PlayerRect.y, PlayerRect.height, CurHP, MaxHP);
                }
                
                DrawArmorEsp(draw, pawn, PlayerRect);                
                
                if (Config.ESPMenu.Distance && distanceToMe <= 300.0f) {
                    float scaleFactor = 1.0f;
                    if (distanceToMe >= 19.0f) {
                        scaleFactor = 1.3f;
                    } else if (distanceToMe >= 17.0f) {
                        scaleFactor = 1.2f;
                    } else if (distanceToMe >= 15.0f) {
                        scaleFactor = 1.1f;
                    }
                    
                    std::string s = std::to_string((int)distanceToMe) + "m";
                    float distFontSize = 17.0f * scaleFactor;
                    ImVec2 distTextSize = ImGui::CalcTextSize(s.c_str());
                    distTextSize.x *= (distFontSize / ImGui::GetFontSize());
                    distTextSize.y *= (distFontSize / ImGui::GetFontSize());
                    float distContainerWidth = distTextSize.x + (8.0f * scaleFactor);
                    float distContainerX = HeadSc.x - (distContainerWidth / 2);
                    float distBoxY = sHeight - RootSc.y + (8.0f * scaleFactor);
                    float distBoxHeight = distTextSize.y + (8.0f * scaleFactor);
                    
                    draw->AddRectFilled(ImVec2(distContainerX, distBoxY), ImVec2(distContainerX + distContainerWidth, distBoxY + distBoxHeight), IM_COL32(0, 0, 0, 120));
                    float distTextX = distContainerX + (distContainerWidth - distTextSize.x) / 2;
                    draw->AddText(nullptr, distFontSize, ImVec2(distTextX, distBoxY + (4.0f * scaleFactor)), IM_COL32(255, 255, 255, 255), s.c_str());
                }
              
                if (Config.ESPMenu.Box) {
                    float x = RootSc.x - (boxWidth / 2.0f);
                    float y = sHeight - HeadSc.y;
                    float w = boxWidth;
                    float h = boxHeight;
                    if (Config.ESPMenu.BoxType == EspBoxType::Fill) {
                        DrawEspBoxFilled(draw, x, y, w, h, boxColor, boxThickness);
                    } else if (Config.ESPMenu.BoxType == EspBoxType::Outline) {
                        DrawEspBoxOutline(draw, x, y, w, h, boxColor, boxThickness);
                    } else if (Config.ESPMenu.BoxType == EspBoxType::ThreeD) {
                        DrawEsp3DBox(draw, pEnemyPawn_rootPos, sHeight, boxColor, boxThickness);
                    } else {
                        DrawEspBoxCorner(draw, x, y, w, h, boxColor, boxThickness);
                    }
                }

                if (Config.ESPMenu.EspStyle == EspStyleTarget::EspStyle3DSphere) {
                    DrawEspCylinder(draw, pEnemyPawn_rootPos, sHeight, boxColor);
                } else if (Config.ESPMenu.EspStyle == EspStyleTarget::EspStylePlayerSignal) {
                    DrawEspSignal(draw, pEnemyPawn_rootPos, sHeight, boxColor);
                }
            }
        }
    }

// ================= CODM-STYLE 3-COLUMN COUNTER (PLAYERS / ENEMIES / BOTS) =================
    if (Config.ESPMenu.Count) {
        ImDrawList* hud = ImGui::GetForegroundDrawList();
        const ImVec2 screen = ImGui::GetIO().DisplaySize;

        ImFont* fnt = ImGui::GetFont();
        if (font::inter_semibold) fnt = font::inter_semibold;

        // Layout constants matching the screenshot card
        const float cardW    = 330.0f;
        const float cardH    = 62.0f;
        const float cardX    = (screen.x - cardW) * 0.5f;
        const float cardY    = 18.0f;
        const float rounding = 6.0f;

        const float colW     = cardW / 3.0f;
        const float divX1    = cardX + colW;
        const float divX2    = cardX + colW * 2.0f;

        // Colors (gold/yellow accent, dark bg — exact match to screenshot)
        const ImU32 bgColor      = IM_COL32(0, 0, 0, 230);
        const ImU32 borderColor  = IM_COL32(220, 40, 55, 230);
        const ImU32 labelColor   = IM_COL32(255, 120, 130, 200);
        const ImU32 numColor     = IM_COL32(255, 80, 90, 255);
        const ImU32 divColor     = IM_COL32(120, 25, 30, 160);
        const ImU32 accentColor  = IM_COL32(240, 50, 65, 255);

        // Background card
        hud->AddRectFilled(
            ImVec2(cardX, cardY),
            ImVec2(cardX + cardW, cardY + cardH),
            bgColor, rounding
        );

        // Gold border
        hud->AddRect(
            ImVec2(cardX, cardY),
            ImVec2(cardX + cardW, cardY + cardH),
            borderColor, rounding, 0, 1.6f
        );

        // Top accent stripe
        hud->AddLine(
            ImVec2(cardX + rounding, cardY + 1.5f),
            ImVec2(cardX + cardW - rounding, cardY + 1.5f),
            accentColor, 1.5f
        );

        // Vertical column dividers
        hud->AddLine(ImVec2(divX1, cardY + 8.0f),  ImVec2(divX1, cardY + cardH - 8.0f),  divColor, 1.0f);
        hud->AddLine(ImVec2(divX2, cardY + 8.0f),  ImVec2(divX2, cardY + cardH - 8.0f),  divColor, 1.0f);

        // Helper: centered text in a column
        auto ColText = [&](const char* text, float size, float colCenterX, float y, ImU32 color) {
            ImVec2 ts = fnt->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
            hud->AddText(fnt, size, ImVec2(colCenterX - ts.x * 0.5f, y), color, text);
        };

        const float col0cx = cardX + colW * 0.5f;
        const float col1cx = cardX + colW * 1.5f;
        const float col2cx = cardX + colW * 2.5f;

        const float labelY  = cardY + 9.0f;
        const float numberY = cardY + 24.0f;

        // Column labels
        ColText("PLAYERS", 9.5f, col0cx, labelY, labelColor);
        ColText("ENEMIES", 9.5f, col1cx, labelY, labelColor);
        ColText("BOTS",    9.5f, col2cx, labelY, labelColor);

        // Column numbers
        char s0[8], s1[8], s2[8];
        sprintf(s0, "%d", totalEnemies);
        sprintf(s1, "%d", totalEnemies + totalBots);
        sprintf(s2, "%d", totalBots);

        ColText(s0, 24.0f, col0cx, numberY, numColor);
        ColText(s1, 24.0f, col1cx, numberY, numColor);
        ColText(s2, 24.0f, col2cx, numberY, numColor);
    }

}


void WeaponFireComponent_Instant_CreateBulletLine(uintptr_t thiz, Vector3 startPos, Vector3 dir, bool isDualFire) {
    WeaponHandlerByAstral(thiz, startPos, dir, AimWeaponCategory::Standard, isDualFire);
    oWeaponFireComponent_Instant_CreateBulletLine(thiz, startPos, dir, isDualFire);
    PhantomTrigger::NotifyNativeShot(thiz);
    SmartReloadMarkShotFired();
}

void WeaponFireComponent_Instant_CreateBulletProjectile(void* thiz, Vector3 startPos, Vector3 dir, void* weaponImpact, int itemID, int flySmokeAssetID, bool enableVirtualStartPos, Vector3 virtualStartPos) {
    WeaponHandlerByAstral(thiz, startPos, dir, AimWeaponCategory::Standard, weaponImpact, itemID, flySmokeAssetID, enableVirtualStartPos, virtualStartPos);
    oWeaponFireComponent_Instant_CreateBulletProjectile(thiz, startPos, dir, weaponImpact, itemID, flySmokeAssetID, enableVirtualStartPos, virtualStartPos);
    PhantomTrigger::NotifyNativeShot(reinterpret_cast<uintptr_t>(thiz));
    SmartReloadMarkShotFired();
}

// Shotguns (WeaponFireComponent_InstantSpread) override FireAmmunition and
// CalcWeaponBulletFire/CalcWeaponFire instead of going through the Instant
// CreateBullet* entry points, so bend the base direction here. The bend is
// absolute (dir = target - camera) and idempotent if CreateBulletLine is
// also called for the same shot; per-pellet spread is applied afterwards by
// the game, so the pellet pattern stays centred on the target.
bool WeaponFireComponent_InstantSpread_CalcWeaponBulletFire(void* thiz, Vector3 startPos, Vector3 dir, void** impactList, float checkRange, bool resetThroughParams) {
    WeaponHandlerByAstral(thiz, startPos, dir, AimWeaponCategory::Shotgun, impactList, checkRange, resetThroughParams);
    return oWeaponFireComponent_InstantSpread_CalcWeaponBulletFire(thiz, startPos, dir, impactList, checkRange, resetThroughParams);
}

// A rocket is not hitscan: it leaves from the muzzle, drops under gravity
// and needs flight time to reach a moving target. Predict the target point
// (lead + drop) so the bent velocity still lands on the target.
static launcher_prediction::ProjectileMotion ReadLauncherMotion(void* thiz, float launchSpeed) {
    float accel = 0.0f, maxSpeed = 0.0f, gravityScale = 1.0f;
    const auto base = reinterpret_cast<uintptr_t>(thiz);
    if (base) {
        managed_read::Read(base, launcher_prediction::kAccelSpeedOffset, accel);
        managed_read::Read(base, launcher_prediction::kMaxSpeedOffset, maxSpeed);
        if (!managed_read::Read(base, launcher_prediction::kGravityScaleOffset, gravityScale))
            gravityScale = 1.0f;
    }
    return launcher_prediction::MakeMotion(launchSpeed, accel, maxSpeed, gravityScale);
}

static bool AimLauncherPoint(uintptr_t target, bool targetIsVehicle, const Vector3& base, const Vector3& origin,
                             const launcher_prediction::ProjectileMotion& motion, Vector3& point) {
    Vector3 targetVelocity = Vector3::zero();
    bool velocityRead = false;
    if (targetIsVehicle) {
        auto getLinearVelocity = reinterpret_cast<Vector3 (*)(void *)>(Class_PhysicsActor_GetLinearVelocity);
        if (getLinearVelocity) {
            targetVelocity = getLinearVelocity((void *)target);
            velocityRead = true;
        }
    } else {
        velocityRead = managed_read::Read(target, launcher_prediction::kPawnVelocityOffset, targetVelocity);
    }
    if (!velocityRead || !launcher_prediction::UsableTargetVelocity(targetVelocity, targetIsVehicle)) {
        targetVelocity = Vector3::zero();
    }
    return launcher_prediction::InterceptPoint(origin, base, targetVelocity, motion, point);
}

// SMRS/RPG/FHJ launchers are WeaponFireComponent_RocketWeapon ->
// WeaponFireComponent_RPG and never call Instant.CreateBullet*. Their
// projectile velocity comes from the virtual CalcInitVelocity (Slot 100),
// which RPG and FHJ inherit from RocketWeapon without overriding, so
// hooking the RocketWeapon implementation covers the whole family. The
// bend keeps the weapon's own launch speed and only changes direction.
Vector3 WeaponFireComponent_RocketWeapon_CalcInitVelocity(void* thiz) {
    if (!oWeaponFireComponent_RocketWeapon_CalcInitVelocity) return Vector3::zero();
    const uintptr_t currentLocalPawn = ((uintptr_t(*)())(Class_Gameplay_get_LocalPawn))();
    const bool jackal = Config.Aim.JackalSilentAim && LocalPawnInJackal(currentLocalPawn);
    const bool bend = (Config.Aim.AimSilent && SilentAimAllowsCategory(AimWeaponCategory::Launcher)) || jackal;
    const bool turn = Config.Aim.Aimbot360;
    if (!bend && !turn) return oWeaponFireComponent_RocketWeapon_CalcInitVelocity(thiz);

    uintptr_t localPawn = 0;
    uintptr_t target = 0;
    bool targetIsVehicle = false;
    Vector3 targetPos;
    const bool resolved = ResolveAimTarget(localPawn, target, targetPos, &targetIsVehicle, !jackal);
    if (turn && resolved) AimTurnTo(localPawn, targetPos);

    Vector3 velocity = oWeaponFireComponent_RocketWeapon_CalcInitVelocity(thiz);
    if (!bend || !resolved || !thiz) return velocity;

    const float speed = Vector3::Magnitude(velocity);
    if (!std::isfinite(speed) || speed <= 2.0f) return velocity;
    auto calcRealStartPos = reinterpret_cast<Vector3 (*)(void *)>(Class_WeaponFireComponent_RocketWeapon_CalcRealStartPos);
    if (!calcRealStartPos) return velocity;
    Vector3 startPos = calcRealStartPos(thiz);
    if (!std::isfinite(startPos.x) || !std::isfinite(startPos.y) || !std::isfinite(startPos.z)) return velocity;

    Vector3 point = targetPos;
    if (Config.Aim.LauncherPrediction) {
        const auto motion = ReadLauncherMotion(thiz, speed);
        if (!AimLauncherPoint(target, targetIsVehicle, targetPos, startPos, motion, point)) point = targetPos;
    }
    Vector3 delta = point - startPos;
    const float len = Vector3::Magnitude(delta);
    if (!std::isfinite(len) || len <= 0.001f) return velocity;
    return delta * (speed / len);
}

// Vehicle weapons (Jackal cannon, vehicle heavy guns, vehicle RPGs) override
// CalcInitVelocity outside the RocketWeapon chain. When Jackal Silent Aim is
// on and the local pawn pilots the Jackal, bend their launch velocity with
// the same lead/drop prediction as SMRS.
template <typename CalcStartPos>
static Vector3 JackalVehicleLaunchVelocity(void *thiz, Vector3 (*original)(void *), CalcStartPos calcStartPos) {
    Vector3 velocity = original(thiz);
    if (!Config.Aim.JackalSilentAim || !thiz) return velocity;
    uintptr_t localPawn = ((uintptr_t(*)())(Class_Gameplay_get_LocalPawn))();
    if (!LocalPawnInJackal(localPawn)) return velocity;
    const float speed = Vector3::Magnitude(velocity);
    if (!std::isfinite(speed) || speed <= 2.0f) return velocity;

    uintptr_t target = 0;
    bool targetIsVehicle = false;
    Vector3 targetPos;
    if (!ResolveAimTarget(localPawn, target, targetPos, &targetIsVehicle, false)) return velocity;
    const Vector3 startPos = calcStartPos ? calcStartPos(thiz) : Vector3::zero();
    if (!std::isfinite(startPos.x) || !std::isfinite(startPos.y) || !std::isfinite(startPos.z)) return velocity;

    Vector3 point = targetPos;
    if (Config.Aim.LauncherPrediction) {
        const auto motion = ReadLauncherMotion(thiz, speed);
        if (!AimLauncherPoint(target, targetIsVehicle, targetPos, startPos, motion, point)) point = targetPos;
    }
    const Vector3 delta = point - startPos;
    const float len = Vector3::Magnitude(delta);
    if (!std::isfinite(len) || len <= 0.001f) return velocity;
    return delta * (speed / len);
}

Vector3 WeaponFireComponent_VehicleCannon_CalcInitVelocity(void *thiz) {
    if (!oWeaponFireComponent_VehicleCannon_CalcInitVelocity) return Vector3::zero();
    return JackalVehicleLaunchVelocity(thiz, oWeaponFireComponent_VehicleCannon_CalcInitVelocity,
        reinterpret_cast<Vector3 (*)(void *)>(Class_WeaponFireComponent_VehicleCannon_CalcRealStartPos));
}

Vector3 WeaponFireComponent_VehicleHeavyGun_CalcInitVelocity(void *thiz) {
    if (!oWeaponFireComponent_VehicleHeavyGun_CalcInitVelocity) return Vector3::zero();
    return JackalVehicleLaunchVelocity(thiz, oWeaponFireComponent_VehicleHeavyGun_CalcInitVelocity,
        reinterpret_cast<Vector3 (*)(void *)>(Class_WeaponFireComponent_VehicleHeavyGun_GetStartPos));
}

Vector3 WeaponFireComponent_VehicleRPG_CalcInitVelocity(void *thiz) {
    if (!oWeaponFireComponent_VehicleRPG_CalcInitVelocity) return Vector3::zero();
    return JackalVehicleLaunchVelocity(thiz, oWeaponFireComponent_VehicleRPG_CalcInitVelocity,
        reinterpret_cast<Vector3 (*)(void *)>(Class_WeaponFireComponent_VehicleRPG_CalcRealStartPos));
}
