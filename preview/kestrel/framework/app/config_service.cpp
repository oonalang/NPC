
// ================================================================================
// Original upload at: @imguisource_bot
// Channels: @ImGui_Source_FIXNEY (ImGui Source), @il2cpp_src (shit src 🧨)
// ================================================================================

#include "app/config_service.h"
#include "helpers/toast.h"
#include "theme/config.h"

#include "imgui.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

namespace config_service
{
    namespace
    {
        // Settings are plain values, so a config can be copied byte for byte and shared as text.
        static_assert(std::is_trivially_copyable_v<features>);

        struct saved
        {
            configs_page::entry entry;
            features            values;
        };

        std::vector<saved>               configs;
        std::vector<configs_page::entry> listed;
        int                              active_index = -1;

        const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        std::string code_prefix() { return std::string(config::name) + ":"; }

        std::string encode(const features& f)
        {
            const unsigned char* bytes = (const unsigned char*)&f;
            std::string out = code_prefix();
            for (size_t i = 0; i < sizeof(f); i += 3)
            {
                const unsigned v = bytes[i] << 16 | (i + 1 < sizeof(f) ? bytes[i + 1] << 8 : 0) | (i + 2 < sizeof(f) ? bytes[i + 2] : 0);
                out += base64[(v >> 18) & 63];
                out += base64[(v >> 12) & 63];
                out += i + 1 < sizeof(f) ? base64[(v >> 6) & 63] : '=';
                out += i + 2 < sizeof(f) ? base64[v & 63] : '=';
            }
            return out;
        }

        bool decode(const char* text, features& out)
        {
            const std::string prefix = code_prefix();
            if (!text || strncmp(text, prefix.c_str(), prefix.size()) != 0)
                return false;

            std::string bytes;
            unsigned buffer = 0;
            int bits = 0;
            for (const char* p = text + prefix.size(); *p && *p != '='; ++p)
            {
                const char* at = strchr(base64, *p);
                if (!at || !*p)
                    return false;
                buffer = buffer << 6 | (unsigned)(at - base64);
                bits += 6;
                if (bits >= 8)
                {
                    bits -= 8;
                    bytes += (char)((buffer >> bits) & 0xFF);
                }
            }
            if (bytes.size() != sizeof(features))   // a code from another build of the menu
                return false;
            memcpy(&out, bytes.data(), sizeof(features));
            return true;
        }

        void refresh_list()
        {
            listed.clear();
            for (const saved& c : configs)
                listed.push_back(c.entry);
        }

        // Loading changes the values, not where the user is in the menu.
        void apply(const features& from, features& live)
        {
            const int aim_tab = live.aimbot.tab, visuals_tab = live.visuals.tab;
            live = from;
            live.aimbot.tab  = aim_tab;
            live.visuals.tab = visuals_tab;
        }

        void notify(toast::kind kind, const char* format, const std::string& name)
        {
            char message[128];
            snprintf(message, sizeof(message), format, name.c_str());
            toast::show(kind, message);
        }

        std::string unique_name(const char* base)
        {
            std::string name = base;
            for (int n = 2;; ++n)
            {
                bool taken = false;
                for (const saved& c : configs)
                    taken |= c.entry.name == name;
                if (!taken)
                    return name;
                name = std::string(base) + "-" + std::to_string(n);
            }
        }
    }

    void initialize(const features& defaults)
    {
        const std::time_t now = std::time(nullptr);

        features rage = defaults;
        rage.aimbot.rage.enabled   = true;
        rage.aimbot.rage.auto_fire = true;
        rage.aimbot.legit.enabled  = false;
        rage.visuals.players.chams = true;

        features streamer = defaults;
        streamer.visuals.screen.watermark = false;
        streamer.visuals.players.enabled = false;
        streamer.aimbot.legit.smoothing = 14.f;

        configs = {
            { { "legit_main", now - 2 * 86400 }, defaults },
            { { "rage_hvh", now - 5 * 3600 }, rage },
            { { "streamer_safe", now - 12 * 60 }, streamer },
        };
        active_index = 0;
        refresh_list();
    }

    const std::vector<configs_page::entry>& entries() { return listed; }
    int active() { return active_index; }

    void handle(const configs_page::request& request, features& live)
    {
        using configs_page::action;
        const int i = request.index;
        switch (request.what)
        {
        case action::load:
            apply(configs[i].values, live);
            active_index = i;
            notify(toast::kind::success, "Loaded %s", configs[i].entry.name);
            break;

        case action::save:
            configs[i].values = live;
            configs[i].entry.saved_at = std::time(nullptr);
            active_index = i;
            notify(toast::kind::success, "Saved %s", configs[i].entry.name);
            break;

        case action::remove:
            notify(toast::kind::danger, "Deleted %s", configs[i].entry.name);
            configs.erase(configs.begin() + i);
            if (active_index == i)     active_index = -1;
            else if (active_index > i) --active_index;
            break;

        case action::create:
            configs.push_back({ { request.name, std::time(nullptr) }, live });
            active_index = (int)configs.size() - 1;
            notify(toast::kind::success, "Created %s", request.name);
            break;

        case action::copy:
            ImGui::SetClipboardText(encode(live).c_str());
            toast::show(toast::kind::success, "Settings copied to the clipboard");
            break;

        case action::import:
        {
            features imported;
            if (!decode(ImGui::GetClipboardText(), imported))
            {
                toast::show(toast::kind::danger, "The clipboard holds no config code");
                break;
            }
            if ((int)configs.size() >= configs_page::max_configs)
            {
                toast::show(toast::kind::danger, "Six configs at most - delete one first");
                break;
            }
            const std::string name = unique_name("imported");
            configs.push_back({ { name, std::time(nullptr) }, imported });
            notify(toast::kind::success, "Imported as %s", name);
            break;
        }

        case action::none:
            return;
        }
        refresh_list();
    }
}
