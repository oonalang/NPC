#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace npc_perf {

// The render loop owns this switch. Repeated states never rewrite executable
// pages; unsuccessful writes are retried, including late patch creation.
class PatchSwitch {
public:
    template<class Patch>
    bool Update(Patch& patch, bool requested) {
        if (!patch.isValid()) return false;
        const auto address = patch.get_TargetAddress();
        const auto size = patch.get_PatchSize();
        if (address_ != address || size_ != size) {
            address_ = address;
            size_ = size;
            applied_ = false;
        }
        if (applied_ == requested) return true;
        if (!(requested ? patch.Modify() : patch.Restore())) return false;
#if defined(__ANDROID__)
        // KittyMemory's writer changes page permissions but does not flush
        // the ARM instruction cache. Synchronize once after each transition.
        auto* first = reinterpret_cast<char*>(address);
        __builtin___clear_cache(first, first + size);
#endif
        applied_ = requested;
        return true;
    }
private:
    std::uintptr_t address_ = 0;
    std::size_t size_ = 0;
    bool applied_ = false;
};

template<class Cache>
class FrameScope {
public:
    explicit FrameScope(Cache& cache) : cache_(cache) { cache_.Begin(); }
    ~FrameScope() { cache_.End(); }
    FrameScope(const FrameScope&) = delete;
    FrameScope& operator=(const FrameScope&) = delete;
private:
    Cache& cache_;
};

template<class Value>
class FrameValue {
public:
    void Begin() { if (depth_++ == 0) ready_ = false; }
    void End() { if (--depth_ == 0) { ready_ = false; value_ = {}; } }
    template<class Load>
    Value Get(Load load) {
        if (depth_ == 0) return load();
        if (!ready_) { value_ = load(); ready_ = true; }
        return value_;
    }
private:
    Value value_{};
    unsigned depth_ = 0;
    bool ready_ = false;
};

class ReadablePages {
public:
    void Begin() {
        if (depth_++ == 0 && ++generation_ == 0) {
            entries_ = {};
            generation_ = 1;
        }
    }
    void End() { --depth_; }
    template<class Probe>
    bool Contains(const void* pointer, std::uintptr_t pageSize, Probe probe) {
        const auto address = reinterpret_cast<std::uintptr_t>(pointer);
        if (address == 0 || address > std::numeric_limits<std::uintptr_t>::max() - 3) return false;
        if (depth_ == 0 || pageSize == 0 || address / pageSize != (address + 3) / pageSize)
            return probe(pointer);
        const auto page = address / pageSize;
        auto& entry = entries_[(page ^ (page >> 9)) % entries_.size()];
        if (entry.generation != generation_ || entry.page != page) {
            entry = {page, generation_, probe(pointer)};
        }
        return entry.readable;
    }
private:
    struct Entry {
        std::uintptr_t page = 0;
        std::uint32_t generation = 0;
        bool readable = false;
    };
    std::array<Entry, 512> entries_{};
    std::uint32_t generation_ = 0;
    unsigned depth_ = 0;
};

}
