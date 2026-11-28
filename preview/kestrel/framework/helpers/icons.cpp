
// ================================================================================
// Do not re-upload without credits:
// Bot: @imguisource_bot
// ImGui Source: @ImGui_Source_FIXNEY
// shit src 🧨: @il2cpp_src
// ================================================================================

#include "helpers/icons.h"
#include "core/texture.h"

#include "data/logo/logo_36.h"
#include "data/icons/check_16.h"
#include "data/icons/chevron_down_16.h"
#include "data/icons/circle_check_16.h"
#include "data/icons/copy_16.h"
#include "data/icons/crosshair_20.h"
#include "data/icons/download_16.h"
#include "data/icons/eye_20.h"
#include "data/icons/info_16.h"
#include "data/icons/layers_20.h"
#include "data/icons/paintbrush_20.h"
#include "data/icons/plus_16.h"
#include "data/icons/rotate_ccw_16.h"
#include "data/icons/save_16.h"
#include "data/icons/settings_20.h"
#include "data/icons/trash_2_16.h"
#include "data/icons/user_16.h"
#include "data/icons/zap_20.h"

#include "imgui_internal.h"

namespace
{
    texture loaded[(int)icons::icon::count];

    template <size_t size>
    void add(icons::icon which, const unsigned char (&png)[size])
    {
        loaded[(int)which] = textures::load_from_memory(png, size);
    }
}

namespace icons
{
    void load()
    {
        add(icon::logo,         kLogo36Png);
        add(icon::aimbot,       kCrosshair20Png);
        add(icon::visuals,      kEye20Png);
        add(icon::misc,         kZap20Png);
        add(icon::skins,        kPaintbrush20Png);
        add(icon::configs,      kLayers20Png);
        add(icon::settings,     kSettings20Png);

        add(icon::check,        kCheck16Png);
        add(icon::chevron_down, kChevronDown16Png);
        add(icon::plus,         kPlus16Png);
        add(icon::trash,        kTrash216Png);
        add(icon::save,         kSave16Png);
        add(icon::load,         kDownload16Png);
        add(icon::copy,         kCopy16Png);
        add(icon::reset,        kRotateCcw16Png);
        add(icon::info,         kInfo16Png);
        add(icon::user,         kUser16Png);
        add(icon::success,      kCircleCheck16Png);
    }

    void draw(ImDrawList* dl, icon which, ImVec2 center, ImU32 color)
    {
        const texture& tex = loaded[(int)which];
        if (!tex)
            return;

        // Same size as the texture at a whole-pixel position: one texel per pixel, no blur.
        const ImVec2 extent((float)tex.width, (float)tex.height);
        const ImVec2 min = ImFloor(center - extent * 0.5f + ImVec2(0.5f, 0.5f));
        dl->AddImage(tex.id, min, min + extent, tex.uv0, tex.uv1, color);
    }

    float size(icon which)
    {
        return (float)loaded[(int)which].width;
    }
}
