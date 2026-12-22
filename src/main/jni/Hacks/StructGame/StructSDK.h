#pragma once

#define m_IL2CPPLIB OBFUSCATE("libanogs.so")
#define m_ANOGSLIB OBFUSCATE("libanogs.so")
#include "../Feature/ToString.h"

#define SLEEP_TIME 1000LL / 60LL

uintptr_t Class_Camera_getAllCamera;

class Transform;

class Component {
public:
    Transform *get_transform() {
        auto _Component__get_transform = (Transform *(*)(Component *)) (Class_Component_get_transform);
        return _Component__get_transform(this);
    }
};

class Transform : public Component {
public:
    Vector3 get_position() {
        auto _Transform__get_position = (Vector3 (*)(Transform *)) (Class_Transform_get_position);
        return _Transform__get_position(this);
    }

    void set_position(Vector3 position) {
        auto _Transform__set_position = (void (*)(Transform *, Vector3)) (Class_Transform_set_position);
        if (_Transform__set_position) {
            _Transform__set_position(this, position);
        }
    }

    Quaternion get_rotation() {
        auto _Transform__get_rotation = (Quaternion (*)(Transform *)) (Class_Transform_get_rotation);
        return _Transform__get_rotation ? _Transform__get_rotation(this) : Quaternion::Identity();
    }

    void set_rotation(Quaternion rotation) {
        auto _Transform__set_rotation = (void (*)(Transform *, Quaternion)) (Class_Transform_set_rotation);
        if (_Transform__set_rotation) {
            _Transform__set_rotation(this, rotation);
        }
    }

	//-- Vehicle Size
    void set_localScale(Vector3 scale) {
        auto _Transform__set_localScale = (void (*)(Transform *, Vector3)) (Class_Transform_set_localScale);
        if (_Transform__set_localScale) {
            _Transform__set_localScale(this, scale);
        }
    }
};

class Camera : public Component {
public:
    static npc_perf::FrameValue<Camera*>& FrameCache() {
        static thread_local npc_perf::FrameValue<Camera*> cache;
        return cache;
    }

    static Camera *get_main() {
        return FrameCache().Get([] {
            auto getMain = reinterpret_cast<Camera *(*)()>(Class_Camera_get_main);
            return getMain ? getMain() : nullptr;
        });
    }

    static Vector3 WorldToScreenPoint(Camera *camera, Vector3 position) {
        auto project = reinterpret_cast<Vector3 (*)(Camera *, Vector3)>(Class_Camera_WorldToScreenPoint);
        return camera && project ? project(camera, position) : Vector3::zero();
    }

    Vector3 WorldToScreenPoint(Vector3 position) {
        return WorldToScreenPoint(this, position);
    }
};

class AttackableTargetInfo {
public:
    float m_Health() {
        return *(float *) ((uintptr_t) this + Class_AttackableTarget_m_Health);
    }

    float m_MaxHealth() {
        return *(float *) ((uintptr_t) this + Class_AttackableTarget_m_MaxHealth);
    }

    float m_ExtraHealth() {
        return *(float *) ((uintptr_t) this + Class_AttackableTarget_m_ExtraHealth);
    }

    float m_MaxExtraHealth() {
        return *(float *) ((uintptr_t) this + Class_AttackableTarget_m_MaxExtraHealth);
    }
	
	int m_LadderLevel() {
        return *(int *) ((uintptr_t) this + api26);
    }
    
    int m_LadderScore() {
        return *(int *) ((uintptr_t) this + api27);
    }
    
    int m_Level() {
        return *(int *) ((uintptr_t) this + api28);
    }
    
    int m_KillEnemyCount() {
        return *(int *) ((uintptr_t) this + api29);
    }
    
    int m_DeathCount() {
        return *(int *) ((uintptr_t) this + api30);
    }
    
    int m_AssistCount() {
        return *(int *) ((uintptr_t) this + api31);
    }
};

class AttackableTarget {
public:
    AttackableTargetInfo *m_AttackableInfo() {
        return *(AttackableTargetInfo **) ((uintptr_t) this + Class_AttackableTarget_m_AttackableInfo);
    }
};

class Weapon {
public:
    int get_WeaponID() {
        using GetWeaponIDFunc = int (*)(Weapon*);
        static GetWeaponIDFunc _Weapon__get_WeaponID = (GetWeaponIDFunc)(Weapon_GetWeaponId);
        return _Weapon__get_WeaponID ? _Weapon__get_WeaponID(this) : 0;
    }
};

class Pawn : public AttackableTarget {
public:

    Transform *get_transform() {
        auto _Component__get_transform = (Transform *(*)(Component *)) (Class_Component_get_transform);
        return _Component__get_transform((Component *)this);
    }
    
    Vector3 get_LastPawnPos() {
        auto _Pawn__get_LastPawnPos = (Vector3 (*)(Pawn *)) (Class_Pawn_get_LastPawnPos);
        return _Pawn__get_LastPawnPos(this);
    }

    Vector3 get_HeadPosition() {
        auto _Pawn__get_HeadPosition = (Vector3 (*)(Pawn *)) (Class_Pawn_get_HeadPosition);
        return _Pawn__get_HeadPosition(this);
    }

    Quaternion get_AimRotation() {
        auto _Pawn__get_AimRotation = (Quaternion (*)(Pawn *)) (Class_Pawn_get_AimRotation);
        return _Pawn__get_AimRotation ? _Pawn__get_AimRotation(this) : Quaternion::Identity();
    }

    void SetCurrentMeshRotation(Quaternion rotation) {
        auto _Pawn__SetCurrentMeshRotation = (void (*)(Pawn *, Quaternion)) (Class_Pawn_SetCurrentMeshRotation);
        if (_Pawn__SetCurrentMeshRotation) {
            _Pawn__SetCurrentMeshRotation(this, rotation);
        }
    }

    bool m_IsBot() {
        return *(bool *) ((uintptr_t) this + Class_Pawn_m_IsBot);
    }

    bool m_IsAlive() {
        return *(bool *) ((uintptr_t) this + Class_Pawn_m_IsAlive);
    }

    String *get_PlayerName() {
        auto _Pawn__get_PlayerName = (String * (*)(Pawn *)) (Class_Pawn_get_PlayerName);
        return _Pawn__get_PlayerName(this);
    }

    unsigned int *get_TeamSeatId() {
        auto _Pawn__get_HeadPosition = (unsigned int *(*)(Pawn *)) (Class_Pawn_get_TeamSeatId);
        return _Pawn__get_HeadPosition(this);
    }

    int m_LastFireWeaponName() {
        return *(int *) ((uintptr_t) this + Class_Pawn_m_LastFireWeaponName);
    }

    Weapon* get_CurrentWeapon() {
        using GetCurrentWeaponFunc = Weapon* (*)(Pawn*);
        static GetCurrentWeaponFunc _Pawn__get_CurrentWeapon = (GetCurrentWeaponFunc)(Pawn_get_CurrentWeapon);
        return _Pawn__get_CurrentWeapon ? _Pawn__get_CurrentWeapon(this) : nullptr;
    }
};

class PlayerInfo {
public:
    PlayerInfo *m_PlayerInfo(Pawn *thiz) {
        return *(PlayerInfo **) ((uintptr_t) thiz + Class_Pawn_m_PlayerInfo);
    }

    String *m_NickName(PlayerInfo *thiz) {
        return *(String **) ((uintptr_t) thiz + Class_PlayerInfo_m_NickName);
    }
    
    int m_VestValue() {
        return *(int *) ((uintptr_t) this + Class_PlayerInfo_m_VestValue);
    }

    int m_VestMaxValue() {
        return *(int *) ((uintptr_t) this + Class_PlayerInfo_m_VestMaxValue);
    }
};

class BaseGame {
public:
    List<Pawn *> *EnemyPawns() {
        return *(List<Pawn *> **) ((uintptr_t) this + Class_BaseGame_EnemyPawns);
    }

	//-- Vehicle Scale
    List<uintptr_t> *AllVehicles() {
        return *(List<uintptr_t> **) ((uintptr_t) this + Class_BaseGame_m_AllVehicles);
    }
};

//-- ESP Items
class WeaponConfConfig {
public:
    String *MarkOfName() {
        return *(String **)((uintptr_t)this + Class_LethalAndTacticalConfConfig_MarkOfName);
    }
};

class LethalAndTacticalConfConfig {
public:
    String *MarkOfName() {
        return *(String **)((uintptr_t)this + Class_LethalAndTacticalConfConfig_MarkOfName);
    }
};

class OpenWorldDroppedPickUpData {
public:
    int ItemType() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_ItemType);
    }
    int PickUpType() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_PickUpType);
    }
    int ItemID() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_ItemID);
    }
    int Count() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_Count);
    }
    bool IsInBox() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_IsInBox);
    }
    bool BoxIsOpen() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_BoxIsOpen);
    }
    bool BoxHasItem() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_BoxHasItem);
    }
    int BoxColor() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_BoxColor);
    }
    bool HasDropOut() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_HasDropOut);
    }
    bool IsOutOfRelevant() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpData_IsOutOfRelevant);
    }
};

class BRDroppedPickUpNormal : public Component {
public:
    OpenWorldDroppedPickUpData *get_ItemData() {
        return *(OpenWorldDroppedPickUpData **)((uintptr_t)this + Class_OpenWorldDroppedPickUpBase_ItemData);
    }
    LethalAndTacticalConfConfig *mThrowConf() {
        return *(LethalAndTacticalConfConfig **)((uintptr_t)this + Class_BRDroppedPickUpNormal_mThrowConf);
    }
};

class BRBoxConfig {
public:
    String *Name() {
        return *(String **)((uintptr_t)this + Class_BRBoxConfig_Name);
    }
};

class OpenWorldDroppedPickUpBox : public Component {
public:
    OpenWorldDroppedPickUpData *get_ItemData() {
        return *(OpenWorldDroppedPickUpData **)((uintptr_t)this + Class_OpenWorldDroppedPickUpBase_ItemData);
    }
    BRBoxConfig *mBoxConfig() {
        return *(BRBoxConfig **)((uintptr_t)this + Class_OpenWorldDroppedPickUpBox_mBoxConfig);
    }
    int mBRBoxState() {
        return *(int *)((uintptr_t)this + Class_OpenWorldDroppedPickUpBox_mBRBoxState);
    }
    bool mIsBoxOpen() {
        return *(bool *)((uintptr_t)this + Class_OpenWorldDroppedPickUpBox_mIsBoxOpen);
    }
};

class BRDroppedPickUpMgr {
public:
    Il2CppDictionary<int, BRDroppedPickUpNormal *> *mNormalItemEntityDic() {
        return *(Il2CppDictionary<int, BRDroppedPickUpNormal *> **)((uintptr_t)this + Class_BRDroppedPickUpMgr_mNormalItemEntityDic);
    }
    Il2CppDictionary<int, OpenWorldDroppedPickUpBox *> *mBoxItemEntityDic() {
        return *(Il2CppDictionary<int, OpenWorldDroppedPickUpBox *> **)((uintptr_t)this + Class_BRDroppedPickUpMgr_mBoxItemEntityDic);
    }
};

class BRAirDropData {
public:
    uint32_t ActorId() {
        return *(uint32_t *)((uintptr_t)this + Class_BRAirDropData_ActorId);
    }
    int DropType() {
        return *(int *)((uintptr_t)this + Class_BRAirDropData_DropType);
    }
    int DropState() {
        return *(int *)((uintptr_t)this + Class_BRAirDropData_DropState);
    }
    Vector3 Position() {
        return *(Vector3 *)((uintptr_t)this + Class_BRAirDropData_Position);
    }
    Vector3 Velocity() {
        return *(Vector3 *)((uintptr_t)this + Class_BRAirDropData_Velocity);
    }
    bool IsOpen() {
        return *(bool *)((uintptr_t)this + Class_BRAirDropData_IsOpen);
    }
    bool IsSpawn() {
        return *(bool *)((uintptr_t)this + Class_BRAirDropData_IsSpawn);
    }
};

class BRAirDrop : public Component {
public:
    BRAirDropData *mData() {
        return *(BRAirDropData **)((uintptr_t)this + Class_BRAirDrop_mData);
    }
    int mDropType() {
        return *(int *)((uintptr_t)this + Class_BRAirDrop_mDropType);
    }
    bool mOpened() {
        return *(bool *)((uintptr_t)this + Class_BRAirDrop_mOpened);
    }
    bool mIsMoving() {
        return *(bool *)((uintptr_t)this + Class_BRAirDrop_mIsMoving);
    }
    bool mIsLandGround() {
        return *(bool *)((uintptr_t)this + Class_BRAirDrop_mIsLandGround);
    }
    Vector3 mVelocity() {
        return *(Vector3 *)((uintptr_t)this + Class_BRAirDrop_mVelocity);
    }
    bool mHasLandPos() {
        return *(bool *)((uintptr_t)this + Class_BRAirDrop_mHasLandPos);
    }
    Vector3 mLandPos() {
        return *(Vector3 *)((uintptr_t)this + Class_BRAirDrop_mLandPos);
    }
};

class BRAirDropMgr {
public:
    Il2CppDictionary<uint32_t, BRAirDropData *> *mAirDropDataDic() {
        return *(Il2CppDictionary<uint32_t, BRAirDropData *> **)((uintptr_t)this + Class_BRAirDropMgr_mAirDropDataDic);
    }
    Il2CppDictionary<uint32_t, BRAirDrop *> *mAirDropDic() {
        return *(Il2CppDictionary<uint32_t, BRAirDrop *> **)((uintptr_t)this + Class_BRAirDropMgr_mAirDropDic);
    }
};

class AirDropPlaneMovement {
public:
    bool FallingDown() {
        return *(bool *)((uintptr_t)this + Class_AirDropPlaneMovement_FallingDown);
    }
    bool m_IsMoving() {
        return *(bool *)((uintptr_t)this + Class_AirDropPlaneMovement_m_IsMoving);
    }
    Vector3 m_Velocity() {
        return *(Vector3 *)((uintptr_t)this + Class_AirDropPlaneMovement_m_Velocity);
    }
};

class AirDropPlane : public Component {
public:
    int DropType() {
        return *(int *)((uintptr_t)this + Class_AirDropPlane_mDropType);
    }
    AirDropPlaneMovement *movement() {
        return *(AirDropPlaneMovement **)((uintptr_t)this + Class_AirDropPlane_mPawnMovement);
    }
    Vector3 EndPosition() {
        return *(Vector3 *)((uintptr_t)this + Class_AirDropPlane_mEndPosition);
    }
    Transform *m_Transform() {
        return *(Transform **)((uintptr_t)this + Class_AirDropPlane_mTransform);
    }
    bool IsFallingDown() {
        return *(bool *)((uintptr_t)this + Class_AirDropPlane_mIsFallingDown);
    }
};

class AirDropPlaneManager {
public:
    Il2CppDictionary<uint32_t, AirDropPlane *> *m_PlanePawnMap() {
        return *(Il2CppDictionary<uint32_t, AirDropPlane *> **)((uintptr_t)this + Class_AirDropPlaneManager_m_PlanePawnMap);
    }
};

class MatchGame : public BaseGame {
public:
    BRDroppedPickUpMgr *get_DroppedPickUpMgr() {
        auto _MatchGame__get_DroppedPickUpMgr = (BRDroppedPickUpMgr *(*)(MatchGame *))(Class_MatchGame_get_DroppedPickUpMgr);
        return _MatchGame__get_DroppedPickUpMgr(this);
    }
    BRAirDropMgr *get_AirDropMgr() {
        return *(BRAirDropMgr **)((uintptr_t)this + Class_MatchGame_AirDropMgr);
    }
    AirDropPlaneManager *get_AirDropPlaneMgr() {
        return *(AirDropPlaneManager **)((uintptr_t)this + Class_MatchGame_AirDropPlaneMgr);
    }
}; //--

class GamePlay {
public:
    static Pawn *get_LocalPawn() {
        auto _GamePlay__get_LocalPawn = (Pawn *(*)()) (Class_Gameplay_get_LocalPawn);
        return _GamePlay__get_LocalPawn();
    }

    static MatchGame *get_MatchGame() {
        auto _GamePlay__get_MatchGame = (MatchGame *(*)()) (Class_Gameplay_get_MatchGame);
        return _GamePlay__get_MatchGame();
    }
};

class PhysicsVehicle : public Component {
public:
    EVehicleType vehicleType() {
        return *reinterpret_cast<EVehicleType *>((uintptr_t)this + Class_PhysicsVehicle__vehicleType);
    }
 
 float get_Health() {
        auto _PhysicsVehicle_get_Health = (float (*)(PhysicsVehicle *))(Class_PhysicsVehicle_get_Health);
        return _PhysicsVehicle_get_Health(this);
    }

    Vector3 GetLinearVelocity() {
        auto _PhysicsActor_GetLinearVelocity = (Vector3 (*)(PhysicsVehicle *))(Class_PhysicsActor_GetLinearVelocity);
        return _PhysicsActor_GetLinearVelocity ? _PhysicsActor_GetLinearVelocity(this) : Vector3::zero();
    }
};

#define SLEEP_TIME 1000LL / 60LL
