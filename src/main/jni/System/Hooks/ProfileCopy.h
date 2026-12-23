#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace profile_copy {
inline constexpr int MaxEntries = 100;

struct Entry {
    int mode = 0;
    int rank = 0;
    unsigned level = 0;
    int points = 0;
    std::uint64_t player = 0;
    std::uintptr_t picture = 0;
    std::uint64_t effectExpiry = 0;
    char name[40]{};
};

struct Catalog {
    Entry entries[2][MaxEntries]{};
    int counts[2]{};
};

inline std::mutex mutex;
inline Catalog catalog;
inline std::atomic<bool> capture{false};
inline std::atomic<std::uint64_t> revision{0};
inline std::atomic<int> targetMode{-1};
inline std::atomic<int> targetRank{0};
inline std::atomic<std::uint64_t> targetPlayer{0};

inline void Publish(bool enabled, int mode = -1, int rank = 0, std::uint64_t player = 0) noexcept {
    capture.store(enabled, std::memory_order_release);
    const bool selected = enabled && (mode == 0 || mode == 1);
    targetMode.store(selected ? mode : -1, std::memory_order_release);
    targetRank.store(selected ? rank : 0, std::memory_order_release);
    targetPlayer.store(selected ? player : 0, std::memory_order_release);
}

inline bool Requested() noexcept {
    return capture.load(std::memory_order_acquire);
}

inline void PublishEntries(int mode, const Entry* entries, int count) noexcept {
    if (mode < 0 || mode > 1 || count < 0 || count > MaxEntries) return;
    std::lock_guard<std::mutex> lock(mutex);
    bool changed = catalog.counts[mode] != count;
    if (!changed && count > 0)
        changed = std::memcmp(catalog.entries[mode], entries,
            sizeof(Entry) * static_cast<std::size_t>(count)) != 0;
    if (!changed) return;
    if (count > 0)
        std::memcpy(catalog.entries[mode], entries, sizeof(Entry) * static_cast<std::size_t>(count));
    catalog.counts[mode] = count;
    revision.fetch_add(1, std::memory_order_release);
}

inline void Snapshot(Catalog& out) noexcept {
    std::lock_guard<std::mutex> lock(mutex);
    out = catalog;
}

inline bool Find(int mode, std::uint64_t player, int rank, Entry& out) noexcept {
    if (mode < 0 || mode > 1 || !player) return false;
    std::lock_guard<std::mutex> lock(mutex);
    const int count = catalog.counts[mode];
    for (int index = 0; index < count; ++index) {
        const auto& entry = catalog.entries[mode][index];
        if (entry.player == player && entry.rank == rank) {
            out = entry;
            return true;
        }
    }
    for (int index = 0; index < count; ++index) {
        const auto& entry = catalog.entries[mode][index];
        if (entry.player == player) {
            out = entry;
            return true;
        }
    }
    return false;
}

inline bool Selected(Entry& out) noexcept {
    if (!capture.load(std::memory_order_acquire)) return false;
    return Find(targetMode.load(std::memory_order_acquire),
        targetPlayer.load(std::memory_order_acquire),
        targetRank.load(std::memory_order_acquire), out);
}
}
