#pragma once

#define m_UNITYLIB "libunity.so"
#define m_ANOGSLIB "libanogs.so"

#define SLEEP_TIME 1000LL / 60LL
uintptr_t m_unity;

uintptr_t libs;
uintptr_t Class_Pawn_get_AimRotation;
uintptr_t Class_Component_get_gameObject;
uintptr_t Class_Transform_get_position;
uintptr_t Class_Transform_set_position;
uintptr_t Class_Transform_set_localPosition;
uintptr_t Class_Transform_get_eulerAngles;
uintptr_t Class_Gameplay_get_MatchGame;
uintptr_t Class_Gameplay_get_LocalPawn;
uintptr_t Class_Pawn_get_IsFiring;
uintptr_t Class_Pawn_IsAiming;
uintptr_t Class_Pawn_get_TriggerQuickKnife;
uintptr_t Class_Pawn_set_AimRotation;
uintptr_t Class_Pawn_get_MapShowRotation;
uintptr_t Class_MatchGame_get_DroppedPickUpMgr;

uintptr_t Class_PlayerInfo_m_VestValue;
uintptr_t Class_PlayerInfo_m_VestMaxValue;
uintptr_t Class_Pawn_get_LastPawnPos;
uintptr_t Class_Pawn_get_HeadPosition;
uintptr_t Class_Pawn_get_PlayerName;
uintptr_t Class_Pawn_get_TeamSeatId;
uintptr_t PlayerVisibleC;

//=========={ ImGui Rqd }============
uintptr_t Class_Input_GetTouch;
uintptr_t Class_Input_get_touchSupported;
uintptr_t Class_Input_get_touchCount;
uintptr_t Class_Input_get_mousePosition;
uintptr_t Screen_get_width;
uintptr_t Screen_get_height;
uintptr_t Screen_get_dpi;

//=========={ FIELDS }================
uintptr_t Class_Pawn_m_PlayerInfo;
uintptr_t Class_PlayerInfo_m_IsPlayerDead;
uintptr_t Class_PlayerInfo_m_NickName;
uintptr_t Class_AttackableTarget_m_AttackableInfo;
uintptr_t Class_AttackableTarget_m_Health;
uintptr_t Class_AttackableTarget_m_MaxHealth;
//uintptr_t Class_Pawn_CheckVisible;
uintptr_t Class_AttackableTarget_m_ExtraHealth;
uintptr_t Class_AttackableTarget_m_MaxExtraHealth;
uintptr_t Class_Pawn_m_IsBot;
uintptr_t Class_Pawn_m_IsAlive;
uintptr_t Class_Pawn_IsFadeOut;
uintptr_t Class_Pawn_m_Mesh;
uintptr_t Class_Pawn_m_HeadBone;
uintptr_t Class_BaseGame_EnemyPawns;
uintptr_t Class_Pawn_bDiedRespawn;
uintptr_t Class_Pawn_m_LastFireWeaponName;
uintptr_t Class_PhysicsVehicle_vehicleType;
uintptr_t Class_PhysicsVehicle_get_Health;
uintptr_t Class_BaseGame_m_AllVehicles;
uintptr_t Class_Transform_set_localScale;

uintptr_t Class_PlayerInfo_m_ProfessionChipID;

uintptr_t Class_Physics_Raycast;

//-- Esp Items
// uintptr_t Class_MatchGame_get_DroppedPickUpMgr;
uintptr_t Class_LethalAndTacticalConfConfig_MarkOfName;
uintptr_t Class_BRDroppedPickUpNormal_mThrowConf;
uintptr_t Class_BRDroppedPickUpMgr_mNormalItemEntityDic;
uintptr_t Class_BRDroppedPickUpNormal_ItemConfigType;
uintptr_t Class_BRDroppedPickUpNormal_mWeaponConf;
uintptr_t Class_WeaponConfConfig_LOCID_Name;
uintptr_t Class_LethalAndTacticalConfConfig_LOCID_Name;

uintptr_t api1 = 0x5307FDC;
uintptr_t api2 = 0x5307FEC;
uintptr_t api3 = 0x5307994;
uintptr_t api4 = 0x530005C;
uintptr_t api5 = 0x53000C0;
uintptr_t api6 = 0x5339A00;
uintptr_t api7 = 0x52D5CDC;
uintptr_t api8 = 0x52D5784; 
uintptr_t api9 = 0x52DAEC4;
uintptr_t api10 = 0x532DF40;
uintptr_t api11 = 0x801191C;
uintptr_t api12 = 0x8012814;
uintptr_t api13 = 0x5379778;
uintptr_t api14 = 0x5386048;
uintptr_t api15 = 0x536BAE0;
uintptr_t api16 = 0x4BF6E00;
uintptr_t api17 = 0x538AABC;
uintptr_t api18 = 0x538A478;
uintptr_t api19 = 0x538A968;
uintptr_t api20 = 0x538A780;
uintptr_t api21 = 0x53080D4;
uintptr_t api22 = 0x535BE4C;
uintptr_t api23 = 0x54A25F8;

//-- Room Info
uintptr_t api24 = 0x5F1;
uintptr_t api25 = 0x530;
uintptr_t api26 = 0x19C;
uintptr_t api27 = 0x198;
uintptr_t api28 = 0x518;
uintptr_t api29 = 0x2D8;
uintptr_t api30 = 0x2F0;
uintptr_t api31 = 0x300;

void UpdateAllOffset(){
#define Class_Input_get_touchCount (m_unity + api1)
#define Class_Input_GetTouch (m_unity + api2)
#define Class_Input_get_mousePosition (m_unity + api3)
#define Class_Screen_get_width (m_unity + api4)
#define Class_Screen_get_height (m_unity + api5)
#define Class_Screen_get_dpi (m_unity + api6)
#define Class_Camera_get_main (m_unity + api7)
#define Class_Camera_WorldToScreenPoint (m_unity + api8)
#define Class_Camera_get_aspect (m_unity + 0x52D4404)
#define Class_Camera_set_aspect (m_unity + 0x52D4420)
#define Class_Component_get_transform (m_unity + api9)
#define Class_Transform_get_position (m_unity + api10)
#define Class_Gameplay_get_MatchGame (m_unity + api11)
#define Class_Gameplay_get_LocalPawn (m_unity + api12)
#define Class_Pawn_get_IsFiring (m_unity + api13)
// Dump 1.6.59: Pawn view type and mesh spin helpers.
// m_ViewType 0x624: 0 = first person, 1 = third person.
// get_IsFirstPersonView 0x538C3E8, get_IsThirdPersonView 0x538C400,
// get_AimRotation 0x5385F80, SetCurrentMeshRotation 0x538B544.
#define Class_Pawn_m_ViewType (0x624)
#define Class_Pawn_get_AimRotation (m_unity + 0x5385F80)
#define Class_Pawn_SetCurrentMeshRotation (m_unity + 0x538B544)
#define Class_Pawn_set_AimRotation (m_unity + api14)
#define Class_Pawn_IsAiming (m_unity + api15)
#define Class_Pawn_get_LocalOrViewTargetPlayerInfo (m_unity + api16)
#define Class_Pawn_get_LastPawnPos (m_unity + api17)
#define Class_Pawn_get_HeadPosition (m_unity + api18)
#define Class_Pawn_get_PlayerName (m_unity + api19)
#define Class_Pawn_get_TeamSeatId (m_unity + api20)
#define Class_Input_get_touchSupported (m_unity + api21)

#define Class_Pawn_m_PlayerInfo (0x5C8)
#define Class_Pawn_m_IsBot (0x5C1)
#define Class_Pawn_m_IsAlive (0x550)
#define Class_Pawn_IsFadeOut (0x5C0)
#define Class_Pawn_m_Mesh (0x630)
#define Class_Pawn_m_HeadBone (0x310)
#define Class_PlayerInfo_m_NickName (0x160)
#define Class_AttackableTarget_m_AttackableInfo (0x78)
#define Class_AttackableTarget_m_Health (0x34)
#define Class_AttackableTarget_m_MaxHealth (0x38)

#define Class_Pawn_m_SpineBone (0x1E18) 
#define Class_Pawn_m_NeckBone (0x1E20)
#define Class_Pawn_m_HipsBone (0x1E28)
#define Class_Pawn_m_LeftAnkleBone (0x1E30) 
#define Class_Pawn_m_RightAnkleBone (0x1E38)

#define Class_MatchGame_get_DroppedPickUpMgr (m_unity + 0x5BDC4C8)
#define Pawn_get_CurrentWeapon (m_unity + api22)
#define Weapon_GetWeaponId (m_unity + api23)

#define Class_Transform_set_localScale (m_unity + 0x534EF70)
// Dump 1.6.59: PhysicsVehicle.m_vehicleType is 0x188 (0x164 is inside
// syncParameters), Pawn.m_CurrentVehicle is 0x348,
// AttackableTargetInfo.m_Camp is 0x58.
#define Class_PhysicsVehicle__vehicleType (0x188)
#define Class_Pawn_m_CurrentVehicle (0x348)
#define Class_AttackableTargetInfo_m_Camp (0x58)
#define Class_BaseGame__m_AllVehicles (0x1A0)
#define Class_PhysicsVehicle_get_Health (m_unity + 0x670D60C)
// Dump 1.6.59: PhysicsActor.GetLinearVelocity Slot 148 RVA 0x66EECF8.
#define Class_PhysicsActor_GetLinearVelocity (m_unity + 0x66EECF8)

#define Class_Transform_set_position (m_unity + 0x52D22E4)
#define Class_Transform_set_localPosition (m_unity + 0x532CAA8)
#define Class_Transform_get_rotation (m_unity + 0x532DEF8)
#define Class_Transform_set_rotation (m_unity + 0x534E858)
#define Class_Time_set_timeScale (m_unity + 0x534D984)
#define Class_Time_get_timeScale (m_unity + 0x52D2370)

#define Class_Weapon_m_FireComponents (0x00)
#define Class_FireComponentArray_m_CurrentComponent (0x00)
#define Class_WeaponFireComponent_m_ClipAmmoCount (0xB8)
#define Class_WeaponFireComponent_m_CarriedAmmoCount (0xAC)
#define Class_WeaponFireComponent_m_BaseClipAmmoCount (0x00)
#define Class_WeaponFireComponent_get_ShotGunGroupNum (m_unity + 0xC2B5620)
// Dump 1.6.59 RVAs for the Silent Aim families the Instant CreateBullet*
// hooks do not reach: shotguns and SMRS/RPG launchers.
#define Class_WeaponFireComponent_InstantSpread_CalcWeaponBulletFire (m_unity + 0xD5472C4)
#define Class_WeaponFireComponent_RocketWeapon_CalcRealStartPos (m_unity + 0xD560B94)
#define Class_WeaponFireComponent_RocketWeapon_CalcInitVelocity (m_unity + 0xD560BF0)
// Dump 1.6.59: vehicle weapon fire components (Jackal cannon, vehicle heavy
// gun, vehicle RPG) override CalcInitVelocity outside the RocketWeapon chain.
#define Class_WeaponFireComponent_VehicleCannon_CalcInitVelocity (m_unity + 0xCCF4CA8)
#define Class_WeaponFireComponent_VehicleCannon_CalcRealStartPos (m_unity + 0xCCF47DC)
#define Class_WeaponFireComponent_VehicleHeavyGun_CalcInitVelocity (m_unity + 0xCCF7AF8)
#define Class_WeaponFireComponent_VehicleHeavyGun_GetStartPos (m_unity + 0xCCF7D60)
#define Class_WeaponFireComponent_VehicleRPG_CalcInitVelocity (m_unity + 0xCCF95F8)
#define Class_WeaponFireComponent_VehicleRPG_CalcRealStartPos (m_unity + 0xCCF8D24)

#define Class_BaseGame_EnemyPawns (0x178)

#define Class_BaseGame_m_World (0x150)
#define Class_BaseWorld_m_ActorList (0x40)

#define Class_PlayerInfo_m_ProfessionChipID 0x1E8
#define Class_PlayerInfo_m_PreProfessionChipID 0xC4
#define Class_PlayerInfo_ChipSkinID 0x3F0
#define Class_BRProfessionChipConfig_ItemID 0x24

#define Class_PlayerInfo_m_VestValue (0x5F8)
#define Class_PlayerInfo_m_VestMaxValue (0x628)

#define Class_Physics_Raycast (m_unity + 0x531D9E8)
//-- ESP Items
// #define Class_MatchGame_get_DroppedPickUpMgr (m_unity + 0x59B4C80)
// #define Weapon_GetWeaponId (m_unity + 0x54A25F8)
// Dump 1.6.59: OpenWorldDroppedPickUpNormal.<ItemConfigType>k__BackingField is
// 0xA0 (0xB0 is Param1); get_ItemConfigType RVA 0x64FAB34 reads [x0+0xA0].
#define Class_BRDroppedPickUpNormal_ItemConfigType (0xA0)
#define Class_BRDroppedPickUpNormal_mThrowConf (0xE8)
#define Class_BRDroppedPickUpNormal_mWeaponConf (0xE0)
#define Class_BRDroppedPickUpNormal_mDroppedPickUpConfig (0xD8)
#define Class_DroppedPickUpConfig_configID (0x68)
#define Class_BRDroppedPickUpMgr_mNormalItemEntityDic (0x118)
#define Class_WeaponConfConfig_LOCID_Name (0x68)
#define Class_LethalAndTacticalConfConfig_LOCID_Name (0x68)
#define Class_LethalAndTacticalConfConfig_MarkOfName (0x50)
// Dump 1.6.59: airdrop, Arsenal (loadout) airdrop and chest ESP.
#define Class_MatchGame_AirDropMgr (0x348)
#define Class_BRAirDropMgr_mAirDropDic (0x58)
#define Class_BRAirDrop_mDropType (0x60)
#define Class_BRAirDrop_mOpened (0x70)
#define Class_BRDroppedPickUpMgr_mBoxItemEntityDic (0x120)
#define Class_OpenWorldDroppedPickUpBox_mBRBoxState (0xD8)
#define Class_OpenWorldDroppedPickUpBox_mIsBoxOpen (0xDC)
// Dump 1.6.59: shared pickup data, chest config and death boxes (lootboxes).
#define Class_OpenWorldDroppedPickUpBase_ItemData (0x50)
#define Class_OpenWorldDroppedPickUpNormal_mDeadBoxEffect (0x158)
#define Class_OpenWorldDroppedPickUpData_ItemType (0x10)
#define Class_OpenWorldDroppedPickUpData_PickUpType (0x14)
#define Class_OpenWorldDroppedPickUpData_ActorId (0x18)
#define Class_OpenWorldDroppedPickUpData_ItemID (0x1C)
#define Class_OpenWorldDroppedPickUpData_Count (0x20)
#define Class_OpenWorldDroppedPickUpData_IsInBox (0x30)
#define Class_OpenWorldDroppedPickUpData_BoxIsOpen (0x8C)
#define Class_OpenWorldDroppedPickUpData_BoxHasItem (0x8D)
#define Class_OpenWorldDroppedPickUpData_BoxColor (0x90)
#define Class_OpenWorldDroppedPickUpData_HasDropOut (0x9C)
#define Class_OpenWorldDroppedPickUpData_IsOutOfRelevant (0xD0)
#define Class_OpenWorldDroppedPickUpBox_mBoxConfig (0xB0)
#define Class_BRBoxConfig_Name (0xA8)
// Dump 1.6.59: incoming airdrop / Arsenal ETA.
#define Class_BRAirDropMgr_mAirDropDataDic (0x50)
#define Class_BRAirDrop_mData (0x58)
#define Class_BRAirDrop_mIsMoving (0xF0)
#define Class_BRAirDrop_mIsLandGround (0xF1)
#define Class_BRAirDrop_mVelocity (0xF4)
#define Class_BRAirDrop_mDestPostion (0x138)
#define Class_BRAirDrop_mHasLandPos (0x184)
#define Class_BRAirDrop_mLandPos (0x188)
#define Class_BRAirDropData_ActorId (0x10)
#define Class_BRAirDropData_DropType (0x14)
#define Class_BRAirDropData_DropState (0x18)
#define Class_BRAirDropData_Position (0x1C)
#define Class_BRAirDropData_Velocity (0x38)
#define Class_BRAirDropData_IsOpen (0x44)
#define Class_BRAirDropData_IsSpawn (0x6C)
#define Class_MatchGame_AirDropPlaneMgr (0x350)
#define Class_AirDropPlaneManager_m_PlanePawnMap (0x38)
#define Class_AirDropPlane_mDropType (0x108)
#define Class_AirDropPlane_mPawnMovement (0x110)
#define Class_AirDropPlane_mStartPosition (0x144)
#define Class_AirDropPlane_mEndPosition (0x150)
#define Class_AirDropPlane_mTransform (0x160)
#define Class_AirDropPlane_mIsFallingDown (0x168)
#define Class_AirDropPlaneMovement_FallingDown (0x1C)
#define Class_AirDropPlaneMovement_m_IsMoving (0x28)
#define Class_AirDropPlaneMovement_m_Velocity (0x2C)
// Dump 1.6.59: Ghost Mode owns the pawn location between game frames.
#define Class_Pawn_m_Location (0x5AC)
#define Class_Pawn_m_LastPawnPos (0x5D0)
#define Class_Pawn_m_InputForward (0x748)
#define Class_Pawn_m_InputLateral (0x74C)

}

bool get_touchSupported(void *instance) {
    return reinterpret_cast<bool(__fastcall *)(void *)>(Class_Input_get_touchSupported)(instance);
}

int get_touchCount() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Input_get_touchCount)();
}

Vector3 get_mousePosition(void *instance) {
    return reinterpret_cast<Vector3(__fastcall *)(void *)>(Class_Input_get_mousePosition)(instance);
}

int get_width() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_width)();
}

int get_height() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_height)();
}

int get_dpi() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_dpi)();
}