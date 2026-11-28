
// ================================================================================
// +------------------------------------------------+
// | TG Bot: @imguisource_bot                       |
// | ImGui Source: @ImGui_Source_FIXNEY                        |
// | shit src 🧨: @il2cpp_src                        |
// +------------------------------------------------+
// ================================================================================

#pragma once
#include "pages/aimbot_page.h"
#include "pages/configs_page.h"
#include "pages/misc_page.h"
#include "pages/skins_page.h"
#include "pages/visuals_page.h"

#include <vector>

// Saved configs: each one is a full copy of the feature settings. Kept in memory for this session;
// this is the place to hook in real storage (a file or a server).
namespace config_service
{
    struct features
    {
        aimbot_page::state  aimbot;
        visuals_page::state visuals;
        misc_page::state    misc;
        skins_page::state   skins;
    };

    void initialize(const features& defaults);

    const std::vector<configs_page::entry>& entries();
    int active();

    // Carries out what the Configs page asked for and shows a notification.
    void handle(const configs_page::request& request, features& live);
}
