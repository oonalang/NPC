
// ================================================================================
// >> TG BOT: @imguisource_bot
// >> CHANNEL: @ImGui_Source_FIXNEY (ImGui Source)
// >> BACKUP: @il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once

struct ImFont;

// Inter for text, Space Grotesk for titles and numbers. Both are compiled into the program.
// `body` is loaded first, so it is also ImGui's default font.
namespace fonts
{
    void load();

    ImFont* body();       // Inter 400, 14
    ImFont* label();      // Inter 500, 13
    ImFont* strong();     // Inter 600, 13
    ImFont* caption();    // Inter 500, 11.5

    ImFont* value();      // Space Grotesk 500, 13 - numbers, key names
    ImFont* heading();    // Space Grotesk 600, 14 - card titles, wordmark
    ImFont* title();      // Space Grotesk 700, 24 - page title
    ImFont* wordmark();   // Space Grotesk 700, 20 - the name next to the logo in the open rail
}
