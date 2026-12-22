#pragma once
#include "ThrowableSkins.h"
#include "../foxcheats/include/json.hpp"

namespace throwable_skins {
// Parsed separately so loaders can apply it only after the whole file loads.
struct Settings {
    bool enabled=false;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> selections;
};
inline void Apply(const Settings& settings) {
    Clear();
    for(const auto& selection:settings.selections) Select(selection.first,selection.second);
    SetEnabled(settings.enabled);
}
inline bool JsonId(const nlohmann::json& entry,const char* key,std::uint32_t& id) {
    const auto found=entry.find(key);
    if(found==entry.end() || !found->is_number_integer()) return false;
    const auto value=found->get<std::int64_t>();
    if(value<=0 || value>UINT32_MAX) return false;
    id=static_cast<std::uint32_t>(value);return true;
}
inline Settings ReadJson(const nlohmann::json& config) {
    Settings settings;
    if(!config.is_object()) return settings;
    const auto skins=config.find("ThrowableSkins");
    if(skins==config.end() || !skins->is_object()) return settings;
    const auto enabled=skins->find("Enabled");
    if(enabled!=skins->end() && enabled->is_boolean()) settings.enabled=enabled->get<bool>();
    const auto rows=skins->find("Selections");
    if(rows==skins->end() || !rows->is_array()) return settings;
    for(const auto& entry:*rows) {
        if(settings.selections.size()>=64) break;
        std::uint32_t base=0,id=0;
        if(entry.is_object() && JsonId(entry,"Base",base) && JsonId(entry,"Config",id))
            settings.selections.emplace_back(base,id);
    }
    return settings;
}
}
