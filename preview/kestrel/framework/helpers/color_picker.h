
// ================================================================================
// Get latest sources from @imguisource_bot
// Join ImGui Source: t.me/ImGui_Source_FIXNEY
// Join shit src 🧨: t.me/il2cpp_src
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "imgui.h"

// The popover a color swatch opens: saturation/value square, hue strip, hex readout and presets.
// The target color changes live while dragging.
namespace color_picker
{
    void open(ImGuiID owner, const rect& anchor, ImU32* target);
    void close();

    bool is_open();
    bool is_open_for(ImGuiID owner);

    void render();
}
