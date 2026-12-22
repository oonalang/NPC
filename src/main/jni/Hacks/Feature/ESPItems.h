#pragma once

#include <cmath>
#include <string>
#include <unordered_map>

#include "ItemNames.h"

// Dropped-pickup item ESP.
// Port of shits.zip "ESP Items/ESPItems.h" (credits @Veltrixzx) onto the
// GR.57 StructSDK types used by this project:
//   MatchGame::get_DroppedPickUpMgr  -> 0x5BDC4C8
//   OpenWorldDroppedPickUpMgr::mNormalItemEntityDic -> 0x118
//   OpenWorldDroppedPickUpNormal::<ItemConfigType>  -> 0xA0
// All field offsets were re-checked against dump1.6.59.

// BREquipPartConfig::GetName() (slot 10) -> 0xA2F9E5C.
// The donor ESP read a guessed "partInfo" pointer at conf+0x20, which is
// CanBeAssembled (bool[]) in 1.6.59, so every attachment fell back to a raw ID.
// GetName() resolves LOCID_Name (0xC0) through the game's localization table.
static constexpr uintptr_t kEquipPartGetNameRva = 0xA2F9E5C;

// BREquipPartConfig.SubItemType (0x78) mirrors EWeaponPartCategory.
inline const char *AttachmentSlotName(int subItemType) {
    switch (subItemType) {
        case 1: return "Optics";
        case 2: return "Muzzle";
        case 3: return "Foregrip";
        case 4: return "Magazine";
        case 5: return "Stock";
        case 8: return "Barrel";
        case 9: return "Bipod";
        case 10: return "Grip";
        case 11: return "Grip";
        case 12: return "Perk";
        case 16: return "Bolt";
        case 17: return "Trigger";
        case 19: return "Front Grip";
        default: return "Attachment";
    }
}

inline std::string EquipPartDisplayName(void *conf, int configID) {
    static std::unordered_map<int, std::string> cache;

    const auto cached = cache.find(configID);
    if (cached != cache.end()) return cached->second;

    std::string name;
    using GetNameFn = String *(*)(void *);
    static GetNameFn getter = nullptr;
    if (!getter) {
        const uintptr_t base = Tools::GetBaseAddress("libunity.so");
        if (base) getter = reinterpret_cast<GetNameFn>(base + kEquipPartGetNameRva);
    }
    if (getter && Tools::IsPtrValid(conf)) {
        String *value = getter(conf);
        if (value && Tools::IsPtrValid(value)) {
            const char *text = value->CString();
            if (text && text[0]) name = text;
        }
    }

    // Only cache a hit: a miss during the loading screen should retry later.
    if (!name.empty()) cache[configID] = name;
    return name;
}

// Death boxes (lootboxes) live in mNormalItemEntityDic too. They are spawned
// with mDeadBoxEffect set (0x158); before that effect is created they still
// carry a box colour and no drop-out flag. Returns true for a lootbox only.
inline bool IsLootboxPickup(BRDroppedPickUpNormal *item, OpenWorldDroppedPickUpData *data) {
    if (!Tools::IsPtrValid(item)) return false;
    if (*(void **)((uintptr_t)item + Class_OpenWorldDroppedPickUpNormal_mDeadBoxEffect) != nullptr)
        return true;
    if (!Tools::IsPtrValid(data)) return false;
    const int itemConfigType =
        *(int *)((uintptr_t)item + Class_BRDroppedPickUpNormal_ItemConfigType);
    if (itemConfigType >= 1 && itemConfigType <= 6) return false;
    return !data->HasDropOut() && data->BoxColor() != 0;
}

// EBRDroppedPickUpType display names for items outside config types 1..6.
inline const char *GenericPickupName(OpenWorldDroppedPickUpData *data) {
    if (!Tools::IsPtrValid(data)) return "Loot";
    switch (data->PickUpType()) {
        case 5: return "Medicine";
        case 7: return "Skill";
        case 8: return "Perk";
        case 10: return "Event Item";
        case 11: return "Collection";
        case 12: return "Consumable";
        case 13: return "Tank Part";
        case 14: return "Tank Blueprint";
        case 15: return "Skill Item";
        case 16:
        case 17: return "Turret";
        case 18: return "Trump Card";
        case 20: return "Scorestreak";
        case 21: return "Armor Plate";
        default: return "Loot";
    }
}

inline void DrawWeaponItemESP(ImDrawList *draw, int sWidth, int sHeight) {
    if (!Config.ESPMenu.WeaponItem) return;

    MatchGame *matchGame = GamePlay::get_MatchGame();
    if (!Tools::IsPtrValid(matchGame)) return;

    Pawn *localPawn = GamePlay::get_LocalPawn();
    const bool hasLocal = Tools::IsPtrValid(localPawn);
    Vector3 localRootPos = Vector3::zero();
    if (hasLocal) {
        localRootPos = localPawn->get_LastPawnPos();
    }

    BRDroppedPickUpMgr *pickupMgr = matchGame->get_DroppedPickUpMgr();
    if (!Tools::IsPtrValid(pickupMgr)) return;

    Il2CppDictionary<int, BRDroppedPickUpNormal *> *items =
        pickupMgr->mNormalItemEntityDic();
    if (!Tools::IsPtrValid(items)) return;

    // valueSlots is a hash table, not a packed list: walk its full capacity
    // and skip null slots. NDictionary::getNumValues() returns that capacity.
    const int capacity = items->getNumValues();
    if (capacity <= 0) return;
    const int slotCount = capacity > 2048 ? 2048 : capacity;

    BRDroppedPickUpNormal **values = items->getValues();
    if (!Tools::IsPtrValid(values)) return;

    Camera *mainCamera = Camera::get_main();
    if (!Tools::IsPtrValid(mainCamera)) return;

    const float maxDistance = Config.ESPMenu.WeaponItemDistance > 0.0f
        ? Config.ESPMenu.WeaponItemDistance : 0.0f;
    ImFont *font = ImGui::GetFont();

    for (int i = 0; i < slotCount; i++) {
        BRDroppedPickUpNormal *item = values[i];
        if (!Tools::IsPtrValid(item)) continue;

        const int itemConfigType =
            *(int *)((uintptr_t)item + Class_BRDroppedPickUpNormal_ItemConfigType);
        OpenWorldDroppedPickUpData *itemData = item->get_ItemData();
        if (IsLootboxPickup(item, itemData)) continue;

        Transform *itemTransform = item->get_transform();
        if (!Tools::IsPtrValid(itemTransform)) continue;

        const Vector3 itemPos = itemTransform->get_position();
        if (!std::isfinite(itemPos.x) || !std::isfinite(itemPos.y) || !std::isfinite(itemPos.z)) continue;
        float distance = 0.0f;
        if (hasLocal) {
            distance = Vector3::Distance(localRootPos, itemPos) / 70.0f;
            if (maxDistance > 0.0f && distance > maxDistance) continue;
        }

        const Vector3 screenPos = mainCamera->WorldToScreenPoint(itemPos);
        if (!std::isfinite(screenPos.x) || !std::isfinite(screenPos.y) || !std::isfinite(screenPos.z) ||
            screenPos.z <= 0.0f) continue;

        std::string itemName;
        ImU32 itemColor = IM_COL32(255, 255, 255, 255);

        if (itemConfigType == 1) {
            WeaponConfConfig *weaponConf = *(WeaponConfConfig **)(
                (uintptr_t)item + Class_BRDroppedPickUpNormal_mWeaponConf);
            if (Tools::IsPtrValid(weaponConf)) {
                const uint32_t itemID = *(uint32_t *)((uintptr_t)weaponConf + 0x40);
                const std::string name = EWeaponConfigIDToString((int)itemID);
                itemName = !name.empty() ? name
                                         : "Weapon [ID:" + std::to_string(itemID) + "]";
            } else {
                itemName = "Weapon";
            }
            itemColor = IM_COL32(255, 215, 0, 255);
        } else if (itemConfigType == 2) {
            void *conf = *(void **)((uintptr_t)item +
                                    Class_BRDroppedPickUpNormal_mDroppedPickUpConfig);
            if (Tools::IsPtrValid(conf)) {
                const uint32_t ammoType = *(uint32_t *)((uintptr_t)conf + 0x14);
                const std::string name = EAmmoTypeToString((int)ammoType);
                itemName = !name.empty() ? name + " Ammo" : "Ammo";
            } else {
                itemName = "Ammo";
            }
            itemColor = IM_COL32(144, 238, 144, 255);
        } else if (itemConfigType == 3) {
            void *conf = *(void **)((uintptr_t)item +
                                    Class_BRDroppedPickUpNormal_mDroppedPickUpConfig);
            if (Tools::IsPtrValid(conf)) {
                const uint32_t configID = *(uint32_t *)((uintptr_t)conf + 0x10);
                const std::string weaponName = EWeaponConfigIDToString((int)configID);
                if (!weaponName.empty()) {
                    itemName = weaponName;
                } else {
                    const std::string throwName = EThrowableTypeToString((int)configID);
                    itemName = !throwName.empty()
                                   ? throwName
                                   : "Throwable [ID:" + std::to_string(configID) + "]";
                }
            } else {
                itemName = "Throwable";
            }
            itemColor = IM_COL32(255, 140, 0, 255);
        } else if (itemConfigType == 4) {
            void *conf = *(void **)((uintptr_t)item +
                                    Class_BRDroppedPickUpNormal_mDroppedPickUpConfig);
            if (Tools::IsPtrValid(conf)) {
                const uint32_t configID = *(uint32_t *)((uintptr_t)conf + 0x10);
                const int subItemType = *(int *)((uintptr_t)conf + 0x78);
                const std::string partName =
                    EquipPartDisplayName(conf, (int)configID);
                // Localized name first, then the slot type. Never a raw ID.
                itemName = !partName.empty() ? partName
                                             : AttachmentSlotName(subItemType);
            } else {
                itemName = "Attachment";
            }
            itemColor = IM_COL32(255, 99, 71, 255);
        } else if (itemConfigType == 5) {
            void *conf = *(void **)((uintptr_t)item +
                                    Class_BRDroppedPickUpNormal_mDroppedPickUpConfig);
            if (Tools::IsPtrValid(conf)) {
                const uint32_t armorType = *(uint32_t *)((uintptr_t)conf + 0x14);
                const std::string name = EArmorTypeToString((int)armorType);
                itemName = !name.empty() ? name : "Armor";
            } else {
                itemName = "Armor";
            }
            itemColor = IM_COL32(135, 206, 250, 255);
        } else if (itemConfigType == 6) {
            itemName = "Bag";
            itemColor = IM_COL32(186, 85, 211, 255);
        } else {
            itemName = GenericPickupName(itemData);
            itemColor = IM_COL32(220, 220, 220, 255);
        }

        const std::string displayText =
            itemName + " [" + std::to_string((int)distance) + "M]";
        const float textWidth = font
            ? font->CalcTextSizeA(15.0f, 1.0e9f, 0.0f, displayText.c_str()).x
            : ImGui::CalcTextSize(displayText.c_str()).x;
        const float textX = screenPos.x - (textWidth * 0.5f);
        const float textY = sHeight - screenPos.y;

        draw->AddText(font, 15.0f, ImVec2(textX + 1.0f, textY + 1.0f),
                      IM_COL32(0, 0, 0, 255), displayText.c_str());
        draw->AddText(font, 15.0f, ImVec2(textX, textY), itemColor,
                      displayText.c_str());
    }
}
