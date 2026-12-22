#pragma once

#include <cmath>
#include <cstdint>
#include <string>

// Container ESP: airdrops, Arsenal (loadout) airdrops and ground chests.
// Dump 1.6.59:
//   MatchGame.<AirDropMgr>k__BackingField -> 0x348 (BRAirDropMgr)
//   BRAirDropMgr.mAirDropDic -> 0x58 (Dictionary<uint, BRAirDrop>)
//   BRAirDrop.mDropType 0x60, mOpened 0x70
//   BRAirDropMgr.get_AirDropDic 0x5AF1F38, BRAirDrop.get_Opened 0x5AE7810
//   BRDroppedPickUpMgr.mBoxItemEntityDic -> 0x120
//     (NDictionary<int, OpenWorldDroppedPickUpBox>, hash layout like Dictionary)
//   OpenWorldDroppedPickUpBox.mIsBoxOpen -> 0xDC
//     (IsBoxOpened 0x94E28E8 reads [x0+0xDC])
// "Hide Closed" hides containers that are not opened yet when enabled.

namespace container_esp {

// eBRAIRDROPBOX_TYPE_LOADOUT: the Arsenal / loadout airdrop.
constexpr int kAirDropLoadoutType = 5;
constexpr int kMaxContainerSlots = 512;

inline void DrawContainerLabel(ImDrawList *draw, int sWidth, int sHeight, const Vector3 &worldPos,
                               Camera *mainCamera, const Vector3 &localPos, bool hasLocal,
                               const std::string &label, ImU32 color) {
    if (!std::isfinite(worldPos.x) || !std::isfinite(worldPos.y) || !std::isfinite(worldPos.z)) return;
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
    if (!Tools::IsPtrValid(drops)) return;

    const int capacity = drops->getNumValues();
    if (capacity <= 0) return;
    BRAirDrop **values = drops->getValues();
    if (!Tools::IsPtrValid(values)) return;

    Camera *mainCamera = Camera::get_main();
    if (!Tools::IsPtrValid(mainCamera)) return;

    Pawn *localPawn = GamePlay::get_LocalPawn();
    const bool hasLocal = Tools::IsPtrValid(localPawn);
    const Vector3 localPos = hasLocal ? localPawn->get_LastPawnPos() : Vector3::zero();

    const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
    for (int i = 0; i < slotCount; i++) {
        BRAirDrop *drop = values[i];
        if (!Tools::IsPtrValid(drop)) continue;

        const bool arsenal = drop->mDropType() == kAirDropLoadoutType;
        if (arsenal ? !Config.ESPMenu.Arsenal : !Config.ESPMenu.Airdrop) continue;
        if (Config.ESPMenu.HideClosed && !drop->mOpened()) continue;

        Transform *dropTransform = drop->get_transform();
        if (!Tools::IsPtrValid(dropTransform)) continue;

        DrawContainerLabel(draw, sWidth, sHeight, dropTransform->get_position(), mainCamera,
                           localPos, hasLocal, arsenal ? "Arsenal Airdrop" : "Airdrop",
                           arsenal ? IM_COL32(0, 200, 255, 255) : IM_COL32(255, 170, 0, 255));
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

    const int slotCount = capacity > kMaxContainerSlots ? kMaxContainerSlots : capacity;
    for (int i = 0; i < slotCount; i++) {
        OpenWorldDroppedPickUpBox *box = values[i];
        if (!Tools::IsPtrValid(box)) continue;
        if (Config.ESPMenu.HideClosed && !box->mIsBoxOpen()) continue;

        Transform *boxTransform = box->get_transform();
        if (!Tools::IsPtrValid(boxTransform)) continue;

        DrawContainerLabel(draw, sWidth, sHeight, boxTransform->get_position(), mainCamera,
                           localPos, hasLocal, "Chest", IM_COL32(180, 255, 120, 255));
    }
}

inline void DrawContainerESP(ImDrawList *draw, int sWidth, int sHeight) {
    DrawAirdropESP(draw, sWidth, sHeight);
    DrawChestESP(draw, sWidth, sHeight);
}

} // namespace container_esp

inline void DrawContainerESP(ImDrawList *draw, int sWidth, int sHeight) {
    container_esp::DrawContainerESP(draw, sWidth, sHeight);
}
