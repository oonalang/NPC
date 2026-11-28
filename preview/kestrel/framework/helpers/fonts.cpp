
// ================================================================================
// TG Links: bot=t.me/imguisource_bot main=t.me/ImGui_Source_FIXNEY extra=t.me/il2cpp_src
// ================================================================================

#include "helpers/fonts.h"
#include "data/fonts/embedded_fonts.h"

#include "imgui.h"

namespace
{
    // Basic Latin + Latin-1, general punctuation (dashes, bullet, ellipsis) and Latin Extended-A.
    const ImWchar latin_ranges[]     = { 0x0020, 0x00FF, 0x2000, 0x206F, 0 };
    const ImWchar latin_ext_ranges[] = { 0x0100, 0x017F, 0 };

    ImFont* body_font     = nullptr;
    ImFont* label_font    = nullptr;
    ImFont* strong_font   = nullptr;
    ImFont* caption_font  = nullptr;
    ImFont* value_font    = nullptr;
    ImFont* heading_font  = nullptr;
    ImFont* title_font    = nullptr;
    ImFont* wordmark_font = nullptr;

    ImFont* add(const embedded_fonts::font_file& file, float size)
    {
        ImFontAtlas* atlas = ImGui::GetIO().Fonts;

        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;   // the bytes are static arrays
        cfg.OversampleH = 1;
        cfg.OversampleV = 1;
        cfg.RasterizerDensity = 1.f;

        ImFont* font = atlas->AddFontFromMemoryTTF((void*)file.latin, (int)file.latin_size, size, &cfg, latin_ranges);
        cfg.MergeMode = true;
        atlas->AddFontFromMemoryTTF((void*)file.latin_ext, (int)file.latin_ext_size, size, &cfg, latin_ext_ranges);
        return font;
    }
}

namespace fonts
{
    void load()
    {
        body_font     = add(embedded_fonts::inter_regular, 14.f);
        label_font    = add(embedded_fonts::inter_medium, 13.f);
        strong_font   = add(embedded_fonts::inter_semibold, 13.f);
        caption_font  = add(embedded_fonts::inter_medium, 11.5f);
        value_font    = add(embedded_fonts::space_grotesk_medium, 13.f);
        heading_font  = add(embedded_fonts::space_grotesk_semibold, 14.f);
        title_font    = add(embedded_fonts::space_grotesk_bold, 24.f);
        wordmark_font = add(embedded_fonts::space_grotesk_bold, 20.f);
    }

    ImFont* body()     { return body_font; }
    ImFont* label()    { return label_font; }
    ImFont* strong()   { return strong_font; }
    ImFont* caption()  { return caption_font; }
    ImFont* value()    { return value_font; }
    ImFont* heading()  { return heading_font; }
    ImFont* title()    { return title_font; }
    ImFont* wordmark() { return wordmark_font; }
}
