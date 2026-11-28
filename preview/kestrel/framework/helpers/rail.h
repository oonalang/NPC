
// ================================================================================
// Source provider: @imguisource_bot
// Channel: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Channel: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "helpers/icons.h"
#include "helpers/rect.h"

// The icon rail on the left: the logo on top, one icon per page, the active one marked by a sliding
// pill. With the mouse over it, it slides open over the page and shows the page names; it closes
// again when the mouse leaves. Call after the page is drawn, so it covers the page.
namespace rail
{
    struct item
    {
        icons::icon icon;
        const char* label;
    };

    // Returns the index of a clicked item, or -1. `interactive` is false while a popup is open.
    int render(const rect& area, const item* items, int count, int active, bool interactive);
}
