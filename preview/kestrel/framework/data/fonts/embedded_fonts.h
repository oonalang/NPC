
// ================================================================================
// Telegram bot: t.me/imguisource_bot
// Telegram channel (ImGui Source): t.me/ImGui_Source_FIXNEY
// Telegram channel (shit src 🧨): t.me/il2cpp_src
// ================================================================================

#pragma once

// TTF files compiled into the program (Inter and Space Grotesk, both SIL OFL - see the .txt files here).
// Each font comes in two parts: basic Latin, and Latin Extended for Central European letters.
namespace embedded_fonts
{
    struct font_file
    {
        const unsigned char* latin;
        unsigned int         latin_size;
        const unsigned char* latin_ext;
        unsigned int         latin_ext_size;
    };

    extern const font_file inter_regular;
    extern const font_file inter_medium;
    extern const font_file inter_semibold;
    extern const font_file space_grotesk_medium;
    extern const font_file space_grotesk_semibold;
    extern const font_file space_grotesk_bold;
}
