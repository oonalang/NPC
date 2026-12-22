#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace camo_selection {
using Row=std::pair<std::uint32_t,std::uint32_t>;
inline constexpr std::uint32_t lootOffset=200;
inline constexpr std::size_t maximum=1024;

struct Settings {
    std::uint32_t blueprints=0;
    std::vector<Row> weapons;
};

inline std::mutex mutex;
inline std::unordered_map<std::uint32_t,std::uint32_t> selected;
inline std::uint32_t blueprintCamo=0;
inline std::atomic<unsigned> revision{1};

inline std::uint32_t Key(std::uint32_t weapon) {
    if(selected.count(weapon)) return weapon;
    if(weapon>lootOffset && selected.count(weapon-lootOffset)) return weapon-lootOffset;
    return 0;
}
inline std::uint32_t Resolve(std::uint32_t weapon) {
    if(!weapon) return 0;
    std::lock_guard<std::mutex> lock(mutex);
    const auto key=Key(weapon);
    return key?selected.at(key):0;
}
inline void Select(std::uint32_t weapon,std::uint32_t camo) {
    if(!weapon || !camo) return;
    std::lock_guard<std::mutex> lock(mutex);
    if(selected.size()>=maximum && !selected.count(weapon)) return;
    selected[weapon]=camo;
    revision.fetch_add(1,std::memory_order_release);
}
inline void Remove(std::uint32_t weapon) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto key=Key(weapon);
    if(!key) return;
    selected.erase(key);
    revision.fetch_add(1,std::memory_order_release);
}
inline std::uint32_t BlueprintCamo() {
    std::lock_guard<std::mutex> lock(mutex);
    return blueprintCamo;
}
inline void SetBlueprintCamo(std::uint32_t camo) {
    std::lock_guard<std::mutex> lock(mutex);
    if(blueprintCamo==camo) return;
    blueprintCamo=camo;
    revision.fetch_add(1,std::memory_order_release);
}
inline Settings Snapshot() {
    Settings settings;
    {
        std::lock_guard<std::mutex> lock(mutex);
        settings.blueprints=blueprintCamo;
        settings.weapons.assign(selected.begin(),selected.end());
    }
    std::sort(settings.weapons.begin(),settings.weapons.end());
    return settings;
}
inline void Apply(const Settings& settings) {
    std::lock_guard<std::mutex> lock(mutex);
    selected.clear();
    for(const auto& row:settings.weapons)
        if(row.first && row.second && selected.size()<maximum) selected[row.first]=row.second;
    blueprintCamo=settings.blueprints;
    revision.fetch_add(1,std::memory_order_release);
}
}
