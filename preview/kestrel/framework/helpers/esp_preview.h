
// ================================================================================
// /// ========================================= ///
// /// Bot: @imguisource_bot
// /// ImGui Source: @ImGui_Source_FIXNEY
// /// shit src 🧨: @il2cpp_src
// /// ========================================= ///
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// The live ESP preview: a mannequin with the overlays the Visuals page switches on and off.
namespace esp_preview
{
    enum class box_kind { full, corners };

    struct style
    {
        bool     box            = true;
        box_kind box_shape      = box_kind::corners;
        ImU32    box_color      = 0;
        bool     name           = true;
        bool     health         = true;
        bool     skeleton       = false;
        ImU32    skeleton_color = 0;
        bool     distance       = true;
        bool     weapon         = false;
        bool     chams          = false;
        ImU32    chams_color    = 0;
    };

    void draw(const char* id, ImDrawList* dl, const rect& area, const style& s);
}
