
// ================================================================================
// Release channel: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Second channel: t.me/il2cpp_src (shit src 🧨)
// Telegram bot: t.me/imguisource_bot
// ================================================================================

#pragma once
#include "data/weapons/skin_catalog.h"
#include "helpers/rect.h"

// The skin changer, as an inventory: the items you made, a catalog to pick a skin from, and a page to
// set wear, pattern, StatTrak and a name tag before saving the item.
namespace skins_page
{
    inline constexpr int max_items = 16;

    struct item
    {
        int   weapon   = 0;
        int   skin     = -1;       // index into skin_catalog::skins, -1 = the default finish
        float wear     = 0.06f;
        float seed     = 0.f;
        bool  stattrak = false;
        float kills    = 0.f;
        char  name_tag[20] = {};
    };

    constexpr int find_skin(int weapon, const char* name)
    {
        const skin_catalog::weapon& w = skin_catalog::weapons[weapon];
        for (int i = w.first; i < w.first + w.count; ++i)
        {
            const char* a = skin_catalog::skins[i].name;
            const char* b = name;
            while (*a && *a == *b) { ++a; ++b; }
            if (*a == *b)
                return i;
        }
        return -1;
    }

    struct state
    {
        // A few items to start with, so the inventory isn't empty.
        item items[max_items] = {
            { 0, find_skin(0, "Redline"), 0.03f, 412.f, true, 1337.f, "" },
            { 2, find_skin(2, "Dragon Lore"), 0.01f, 77.f, false, 0.f, "lore" },
            { 4, find_skin(4, "Kill Confirmed"), 0.02f, 0.f, true, 214.f, "" },
            { 6, find_skin(6, "Fade"), 0.01f, 9.f, false, 0.f, "" },
        };
        int item_count = 4;
        int equipped[skin_catalog::weapon_count] = { 0, -1, 1, -1, 2, -1, 3 };   // item per weapon, -1 = none
    };

    void render(const rect& area, state& s);

}
