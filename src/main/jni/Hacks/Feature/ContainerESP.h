#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "ESPItems.h"

// Container ESP: airdrops, Arsenal (loadout) airdrops, ground chests and
// lootboxes (death boxes).
// Dump 1.6.59:
//   MatchGame.<AirDropMgr>k__BackingField -> 0x348 (BRAirDropMgr)
//   BRAirDropMgr.mAirDropDic -> 0x58 (Dictionary<uint, BRAirDrop>)
//   BRAirDropMgr.mAirDropDataDic -> 0x50 (Dictionary<uint, BRAirDropData>)
//   BRAirDrop.mDropType 0x60, mOpened 0x70, mIsLandGround 0xF1,
//     mVelocity 0xF4, mHasLandPos 0x184, mLandPos 0x188, mData 0x58
//   BRAirDropData.DropType 0x14, DropState 0x18, Position 0x1C, IsOpen 0x44
//   MatchGame.<AirDropPlaneMgr> -> 0x350
//   AirDropPlaneManager.m_PlanePawnMap -> 0x38
//   AirDropPlane.mDropType 0x108, m_EndPosition 0x150, m_Transform 0x160
//   AirDropPlaneMovement.m_Velocity 0x2C
//   BRDroppedPickUpMgr.mBoxItemEntityDic -> 0x120
//     (NDictionary<int, OpenWorldDroppedPickUpBox>, hash layout like Dictionary)
//   OpenWorldDroppedPickUpBox.mIsBoxOpen -> 0xDC, mBoxConfig 0xB0
//   BRBoxConfig.Name -> 0xA8
// "Hide Opened" hides chests, airdrops and arsenals that are already open.
// Incoming drops show the landing point and the estimated seconds to land.

namespace container_esp {

// eBRAIRDROPBOX_TYPE_LOADOUT: the Arsenal / loadout airdrop.
constexpr int kAirDropLoadoutType = 5;
constexpr int kMaxContainerSlots = 512;
constexpr int kDropStateFallDown = 1;
constexpr int kDropStateOnGround = 2;
constexpr int kDropStateStop = 3;

inline bool IsFiniteVector(const Vector3 &v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline bool IsZeroVector(const Vector3 &v) {
    return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f;
}

inline bool ShouldHideOpened(bool opened, bool hideOpened) {
    return hideOpened && opened;
}

inline std::string FormatEta(float seconds) {
    if (!(seconds > 0.0f) || !std::isfinite(seconds)) return "";
    int total = (int)std::ceil(seconds);
    if (total < 1) total = 1;
    return std::to_string(total) + "s";
}

// Time for a falling drop to reach its landing point: height / fall speed.
inline bool EstimateFallEta(const Vector3 &pos, const Vector3 &landPos,
                            const Vector3 &velocity, float &etaOut) {
    if (!std::isfinite(velocity.y) || velocity.y > -0.05f) return false;
    const float height = pos.y - landPos.y;
    if (!std::isfinite(height) || height <= 0.5f) return false;
    const float eta = height / -velocity.y;
    if (!std::isfinite(eta) || eta <= 0.0f || eta > 600.0f) return false;
    etaOut = eta;
    return true;
}

inline std::string ChestName(OpenWorldDroppedPickUpBox *box) {
    if (!Tools::IsPtrValid(box)) return "Chest";
    BRBoxConfig *config = box->mBoxConfig();
    if (Tools::IsPtrValid(config)) {
        String *name = config->Name();
        if (Tools::IsPtrValid(name)) {
            const char *text = name->CString();
            if (text && text[0]) {
                const std::string value(text);
                if (value.size() <= 32) return "Chest: " + value;
            }
        }
    }
    return "Chest";
}

inline bool SpawnedDropExists(Il2CppDictionary<uint32_t, BRAirDrop *> *drops, uint32_t actorId) {
    if (!Tools::IsPtrValid(drops) || actorId == 0) return false;
    const int capacity = drops->getNumValues();
    if (capacity <= 0 || capacity > kMaxContainerSlots) return false;
    uint32_t *keys = drops->getKeys();
    BRAirDrop **values = drops->getValues();
    if (!Tools::IsPtrValid(keys) || !Tools::IsPtrValid(values)) return false;
    for (int i = 0; i < capacity; ++i) {
        if (Tools::IsPtrValid(values[i]) && keys[i] == actorId) return true;
    }
    return false;
}

inline void DrawContainerLabel(ImDrawList *draw, int sWidth, int sHeight, const Vector3 &worldPos,
                               Camera *mainCamera, const Vector3 &localPos, bool hasLocal,
                               const std::string &label, ImU32 color) {
    if (!IsFiniteVector(worldPos)) return;
    const Vector3 screenPos = Camera::WorldToScreenPoint(mainCamera, worldPos);
    if (!std::isfinite(screenPos.x) || !std::isfinite(screenPos.y) || !std::isfinite(screenPos.z) ||
        screenPos.z <= 0.0f || screenPos.x < -100.0f || screenPos.x > sWidth + 100.0f ||
        screenPos.y < -100.0f || screenPos.y > sHeight + 100.0f) return;

    std::string displayText = label;
    if (hasLocal) {
        const float distance = Vector3::Distance(localPos, worldPos) / 70.0f;
        displayText += " [" + std::to_string((int)distance) + "M]";
    }

    const ImVec2 textSize = ImGui::CalcTextSize(displayText.c_str());
    const float textX = screenPos.x - (textSize.x / 2.0f);
    const float textY = sHeight - screenPos.y;

    draw->AddText(nullptr, 15.0f, ImVec2(textX - 1.0f, textY - 1.0f), IM_COL32(0, 0, 0, 255), displayText.c_str());
    draw->AddText(nullptr, 15.0f, ImVec2(textX + 1.0f, textY - 1.0f), IM_COL32(0, 0, 0, 255), displayText.c_str());
    draw->AddText(nullptr, 15.0f, ImVec2(textX - 1.0f, textY + 1.0f), IM_COL32(0, 0, 0, 255), displayText.c_str());
    draw->AddText(nullptr, 15.0f, ImVec2(textX + 1.0f, textY + 1.0f), IM_COL32(0, 0, 0, 255), displayText.c_str());
    draw->AddText(nullptr, 15.0f, ImVec2(textX, textY), color, displayText.c_str());
}

inline void DrawAirdropESP(ImDrawList *draw, int sWidth, int sHeight) {
    if (!Config.ESPMenu.Airdrop && !Config.ESPMenu.Arsenal) return;

    MatchGame *matchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(matchGame)) return;

    BRAirDropMgr *airDropMgr = matchGame->get_AirDropMgr();
    if (!Tools::IsPtrValid(airDropMgr)) return;

    Il2CppDictionary<uint32_t, BRAirDrop *> *drops = airDropMgr->mAirDropDic();
    Il2CppDictionary<uint32_t, BRAirDropData *> *dataDic = airDropMgr->mAirDropDataDic();
    const bool dropsValid = Tools::IsPtrValid(drops);
    const bool dataValid = Tools::IsPtrValid(dataDic);
    if (!dropsValid && !dataValid) return;

    Camera *mainCamera = Camera::get_main();
    if (!Tools::IsPtrValid(mainCamera)) return;

    Pawn *localPawn = GamePlay::get_LocalPawn();
    const bool hasLocal = Tools::IsPtrValid(localPawn);
    const Vector3 localPos = hasLocal ? localPawn->get_LastPawnPos() : Vector3::zero();

    const bool hideOpened = Config.ESPMenu.HideOpened;
    const ImU32 airdropColor = IM_COL32(255, 170, 0, 255);
    const ImU32 arsenalColor = IM_COL32(0, 200, 255, 255);
    bool hasVisibleDrop[2] = {false, false};

    if (dropsValid) {
        const int capacity = drops->getNumValues();
        BRAirDrop **values = capacity > 0 ? drops->getValues() : nullptr;
        if (Tools::IsPtrValid(values)) {
            const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
            for (int i = 0; i < slotCount; ++i) {
                BRAirDrop *drop = values[i];
                if (!Tools::IsPtrValid(drop)) continue;

                BRAirDropData *data = drop->mData();
                const bool dataPtrValid = Tools::IsPtrValid(data);
                int dropType = drop->mDropType();
                if (dataPtrValid) dropType = data->DropType();
                const bool arsenal = dropType == kAirDropLoadoutType;
                if (arsenal ? !Config.ESPMenu.Arsenal : !Config.ESPMenu.Airdrop) continue;

                const bool opened = drop->mOpened() || (dataPtrValid && data->IsOpen());
                if (ShouldHideOpened(opened, hideOpened)) continue;

                Transform *dropTransform = drop->get_transform();
                if (!Tools::IsPtrValid(dropTransform)) continue;
                const Vector3 pos = dropTransform->get_position();
                if (!IsFiniteVector(pos) || IsZeroVector(pos)) continue;

                hasVisibleDrop[arsenal ? 1 : 0] = true;

                bool landed = drop->mIsLandGround();
                if (dataPtrValid) {
                    const int state = data->DropState();
                    if (state == kDropStateOnGround || state == kDropStateStop) landed = true;
                    else if (state == kDropStateFallDown) landed = false;
                }

                const std::string base = arsenal ? "Arsenal" : "Airdrop";
                std::string label = base;
                Vector3 drawPos = pos;

                if (!landed) {
                    Vector3 landPos = pos;
                    const bool hasLandPos = drop->mHasLandPos();
                    if (hasLandPos) {
                        const Vector3 lp = drop->mLandPos();
                        if (IsFiniteVector(lp) && !IsZeroVector(lp)) landPos = lp;
                    }
                    float eta = 0.0f;
                    bool hasEta = false;
                    if (hasLandPos) {
                        hasEta = EstimateFallEta(pos, landPos, drop->mVelocity(), eta);
                        if (!hasEta && dataPtrValid)
                            hasEta = EstimateFallEta(pos, landPos, data->Velocity(), eta);
                        drawPos = landPos;
                    }
                    if (hasLandPos && hasEta)
                        label += " landing in " + FormatEta(eta);
                    else
                        label += " incoming";
                }
                if (opened) label += " (Open)";

                DrawContainerLabel(draw, sWidth, sHeight, drawPos, mainCamera, localPos, hasLocal,
                                   label, arsenal ? arsenalColor : airdropColor);
            }
        }
    }

    // Drop entries that exist before the drop entity is spawned (or while it
    // is not in mAirDropDic yet). No landing point is stored here, so these
    // only show "incoming".
    if (dataValid) {
        const int capacity = dataDic->getNumValues();
        BRAirDropData **values = capacity > 0 ? dataDic->getValues() : nullptr;
        if (Tools::IsPtrValid(values)) {
            const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
            for (int i = 0; i < slotCount; ++i) {
                BRAirDropData *data = values[i];
                if (!Tools::IsPtrValid(data)) continue;
                if (SpawnedDropExists(drops, data->ActorId())) continue;

                const bool arsenal = data->DropType() == kAirDropLoadoutType;
                if (arsenal ? !Config.ESPMenu.Arsenal : !Config.ESPMenu.Airdrop) continue;
                if (ShouldHideOpened(data->IsOpen(), hideOpened)) continue;

                const Vector3 pos = data->Position();
                if (!IsFiniteVector(pos) || IsZeroVector(pos)) continue;

                const int state = data->DropState();
                const bool landed = state == kDropStateOnGround || state == kDropStateStop;
                std::string label = arsenal ? "Arsenal" : "Airdrop";
                if (!landed) label += " incoming";
                if (data->IsOpen()) label += " (Open)";
                DrawContainerLabel(draw, sWidth, sHeight, pos, mainCamera, localPos, hasLocal,
                                   label, arsenal ? arsenalColor : airdropColor);
            }
        }
    }

    // Incoming drop plane: show the drop zone and when the plane gets there.
    AirDropPlaneManager *planeMgr = matchGame->get_AirDropPlaneMgr();
    if (!Tools::IsPtrValid(planeMgr)) return;
    Il2CppDictionary<uint32_t, AirDropPlane *> *planes = planeMgr->m_PlanePawnMap();
    if (!Tools::IsPtrValid(planes)) return;
    const int capacity = planes->getNumValues();
    AirDropPlane **values = capacity > 0 ? planes->getValues() : nullptr;
    if (!Tools::IsPtrValid(values)) return;

    const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
    for (int i = 0; i < slotCount; ++i) {
        AirDropPlane *plane = values[i];
        if (!Tools::IsPtrValid(plane)) continue;
        const bool arsenal = plane->DropType() == kAirDropLoadoutType;
        if (arsenal ? !Config.ESPMenu.Arsenal : !Config.ESPMenu.Airdrop) continue;
        if (hasVisibleDrop[arsenal ? 1 : 0]) continue;
        if (plane->IsFallingDown()) continue;

        const Vector3 endPos = plane->EndPosition();
        if (!IsFiniteVector(endPos) || IsZeroVector(endPos)) continue;

        Vector3 planePos = endPos;
        Transform *planeTransform = plane->m_Transform();
        if (!Tools::IsPtrValid(planeTransform)) planeTransform = plane->get_transform();
        if (Tools::IsPtrValid(planeTransform)) {
            const Vector3 p = planeTransform->get_position();
            if (IsFiniteVector(p) && !IsZeroVector(p)) planePos = p;
        }

        float eta = 0.0f;
        bool hasEta = false;
        AirDropPlaneMovement *movement = plane->movement();
        if (Tools::IsPtrValid(movement)) {
            const Vector3 velocity = movement->m_Velocity();
            const float horizontalSpeed = std::sqrt(velocity.x * velocity.x + velocity.z * velocity.z);
            const float dx = endPos.x - planePos.x;
            const float dz = endPos.z - planePos.z;
            const float distance = std::sqrt(dx * dx + dz * dz);
            if (std::isfinite(horizontalSpeed) && horizontalSpeed > 1.0f && std::isfinite(distance)) {
                eta = distance / horizontalSpeed;
                hasEta = std::isfinite(eta) && eta > 0.0f && eta <= 600.0f;
            }
        }
        std::string label = arsenal ? "Arsenal drop point" : "Airdrop drop point";
        if (hasEta) label += " in " + FormatEta(eta);
        DrawContainerLabel(draw, sWidth, sHeight, endPos, mainCamera, localPos, hasLocal,
                           label, arsenal ? arsenalColor : airdropColor);
    }
}

inline void DrawChestESP(ImDrawList *draw, int sWidth, int sHeight) {
    if (!Config.ESPMenu.Chest) return;

    MatchGame *matchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(matchGame)) return;

    BRDroppedPickUpMgr *pickupMgr = matchGame->get_DroppedPickUpMgr();
    if (!Tools::IsPtrValid(pickupMgr)) return;

    Il2CppDictionary<int, OpenWorldDroppedPickUpBox *> *boxes = pickupMgr->mBoxItemEntityDic();
    if (!Tools::IsPtrValid(boxes)) return;

    const int capacity = boxes->getNumValues();
    if (capacity <= 0) return;
    OpenWorldDroppedPickUpBox **values = boxes->getValues();
    if (!Tools::IsPtrValid(values)) return;

    Camera *mainCamera = Camera::get_main();
    if (!Tools::IsPtrValid(mainCamera)) return;

    Pawn *localPawn = GamePlay::get_LocalPawn();
    const bool hasLocal = Tools::IsPtrValid(localPawn);
    const Vector3 localPos = hasLocal ? localPawn->get_LastPawnPos() : Vector3::zero();

    const bool hideOpened = Config.ESPMenu.HideOpened;
    const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
    for (int i = 0; i < slotCount; i++) {
        OpenWorldDroppedPickUpBox *box = values[i];
        if (!Tools::IsPtrValid(box)) continue;

        const bool opened = box->mIsBoxOpen();
        if (ShouldHideOpened(opened, hideOpened)) continue;

        Transform *boxTransform = box->get_transform();
        if (!Tools::IsPtrValid(boxTransform)) continue;

        std::string label = ChestName(box);
        if (opened) label += " (Open)";
        DrawContainerLabel(draw, sWidth, sHeight, boxTransform->get_position(), mainCamera,
                           localPos, hasLocal, label, IM_COL32(180, 255, 120, 255));
    }
}

inline void DrawLootboxESP(ImDrawList *draw, int sWidth, int sHeight) {
    if (!Config.ESPMenu.Lootbox) return;

    MatchGame *matchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(matchGame)) return;

    BRDroppedPickUpMgr *pickupMgr = matchGame->get_DroppedPickUpMgr();
    if (!Tools::IsPtrValid(pickupMgr)) return;

    Il2CppDictionary<int, BRDroppedPickUpNormal *> *items = pickupMgr->mNormalItemEntityDic();
    if (!Tools::IsPtrValid(items)) return;

    const int capacity = items->getNumValues();
    if (capacity <= 0) return;
    BRDroppedPickUpNormal **values = items->getValues();
    if (!Tools::IsPtrValid(values)) return;

    Camera *mainCamera = Camera::get_main();
    if (!Tools::IsPtrValid(mainCamera)) return;

    Pawn *localPawn = GamePlay::get_LocalPawn();
    const bool hasLocal = Tools::IsPtrValid(localPawn);
    const Vector3 localPos = hasLocal ? localPawn->get_LastPawnPos() : Vector3::zero();

    const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
    for (int i = 0; i < slotCount; ++i) {
        BRDroppedPickUpNormal *item = values[i];
        if (!Tools::IsPtrValid(item)) continue;

        OpenWorldDroppedPickUpData *data = item->get_ItemData();
        if (!IsLootboxPickup(item, data)) continue;
        if (Tools::IsPtrValid(data) && data->IsOutOfRelevant()) continue;

        Transform *itemTransform = item->get_transform();
        if (!Tools::IsPtrValid(itemTransform)) continue;

        DrawContainerLabel(draw, sWidth, sHeight, itemTransform->get_position(), mainCamera,
                           localPos, hasLocal, "Lootbox", IM_COL32(255, 105, 220, 255));
    }
}

inline void DrawContainerESP(ImDrawList *draw, int sWidth, int sHeight) {
    DrawAirdropESP(draw, sWidth, sHeight);
    DrawChestESP(draw, sWidth, sHeight);
    DrawLootboxESP(draw, sWidth, sHeight);
}

} // namespace container_esp

inline void DrawContainerESP(ImDrawList *draw, int sWidth, int sHeight) {
    container_esp::DrawContainerESP(draw, sWidth, sHeight);
}
