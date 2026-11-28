
// ================================================================================
// >> TG BOT: @imguisource_bot
// >> CHANNEL: @ImGui_Source_FIXNEY (ImGui Source)
// >> BACKUP: @il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once


// The application: the game backdrop, the overlay drawn over it and the menu. main.cpp owns the
// window and the renderer and calls these.
namespace gui
{
    const wchar_t* title();

    void initialize();
    void shutdown();
    void render();
    bool visible();
    void toggle();
    void cancel_touch();

}
