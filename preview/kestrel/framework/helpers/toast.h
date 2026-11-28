
// ================================================================================
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Telegram Bot: t.me/imguisource_bot
// ImGui Source: t.me/ImGui_Source_FIXNEY
// shit src 🧨: t.me/il2cpp_src
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// Notifications live in the menu's status bar: a message rises into it from below, a thin line on the
// bar's top edge runs down while it is shown, then it rises out and the bar's own content comes back.
namespace toast
{
    enum class kind { success, info, danger };

    void show(kind k, const char* message);

    // 0 = nothing shown .. 1 = a message fills the slot. The status bar fades its own content by this.
    float presence();

    // `bar` is the whole status bar (for the timer line), `slot` the part the message is drawn in.
    void render(ImDrawList* dl, const rect& bar, const rect& slot);
}
