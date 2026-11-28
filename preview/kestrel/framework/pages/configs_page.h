
// ================================================================================
// Telegram community:
// Bot: @imguisource_bot
// ImGui Source: @ImGui_Source_FIXNEY
// shit src 🧨: @il2cpp_src
// ================================================================================

#pragma once
#include "helpers/rect.h"
#include "helpers/text_field.h"

#include <ctime>
#include <string>
#include <vector>

// The page only shows the configs and reports what the user asked for; the config service in app/
// owns the saved settings and carries the requests out.
namespace configs_page
{
    inline constexpr int max_configs = 6;

    struct entry
    {
        std::string name;
        std::time_t saved_at = 0;
    };

    enum class action { none, load, save, remove, create, copy, import };

    struct request
    {
        action      what  = action::none;
        int         index = -1;
        std::string name;
    };

    struct state
    {
        text_field::state new_name;
        int   confirm_delete = -1;
        float confirm_since  = 0.f;
        int   startup        = 0;
        bool  autosave       = true;
    };

    request render(const rect& area, state& s, const std::vector<entry>& configs, int active);
}
