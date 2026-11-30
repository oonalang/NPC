#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <initializer_list>

namespace red_wallhack {
enum class Status { Waiting, Ready, Unavailable };
inline std::atomic<Status> status{Status::Waiting};
struct Options { bool enabled; float range; };
inline std::atomic<std::uint64_t> settings{0x42480000u};
inline float Normalize(float range) noexcept {
    return std::isfinite(range) ? std::clamp(range,5.f,200.f) : 50.f;
}
inline void Publish(bool enabled, float range) noexcept {
    range=Normalize(range);
    std::uint32_t bits=0;
    std::memcpy(&bits,&range,sizeof(bits));
    settings.store(std::uint64_t(bits)|(std::uint64_t(enabled)<<32),std::memory_order_release);
}
inline Options Read() noexcept {
    const auto value=settings.load(std::memory_order_acquire);
    const auto bits=static_cast<std::uint32_t>(value);
    float range=0.f;
    std::memcpy(&range,&bits,sizeof(bits));
    return {bool(value>>32),Normalize(range)};
}
inline bool NeedsProbe() noexcept {
    return Read().enabled && status.load(std::memory_order_acquire)==Status::Waiting;
}
inline const char* StatusText() noexcept {
    switch(status.load(std::memory_order_acquire)) {
        case Status::Ready: return "Ready";
        case Status::Unavailable: return "Unavailable on this build";
        default: return "Waiting for game checks";
    }
}
inline bool BranchWord(std::uintptr_t from,std::uintptr_t to,std::uint32_t& word) noexcept {
    if ((from|to)&3u) return false;
    constexpr std::uintptr_t span=std::uintptr_t{1}<<27;
    if (to>=from ? to-from>=span : from-to>span) return false;
    const auto delta=to>=from ? static_cast<std::int64_t>(to-from) : -static_cast<std::int64_t>(from-to);
    word=0x14000000u | (static_cast<std::uint32_t>(delta/4)&0x03ffffffu);
    return true;
}
}

#if defined(__ANDROID__) && defined(__aarch64__) && !defined(STUDIO_STANDALONE_PREVIEW)
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include <sys/mman.h>
#include <unistd.h>
#include <mutex>

namespace red_wallhack {
using Meta=const void*;
using Eye=bool(*)(void*,Meta);
using Distance=float(*)(void*,Meta);
inline std::atomic<Eye> originalEye{nullptr};
inline std::atomic<Distance> originalDistance{nullptr};
inline bool EyeHook(void* instance,Meta meta) {
    const auto original=originalEye.load(std::memory_order_acquire);
    if (!original) return false;
    if (instance && status.load(std::memory_order_acquire)==Status::Ready &&
        Read().enabled && license::Allows(license::Capability::Features)) return true;
    return original(instance,meta);
}
inline float DistanceHook(void* instance,Meta meta) {
    const auto original=originalDistance.load(std::memory_order_acquire);
    if (!original) return 0.f;
    const auto options=Read();
    if (instance && status.load(std::memory_order_acquire)==Status::Ready &&
        options.enabled && license::Allows(license::Capability::Features)) return options.range;
    return original(instance,meta);
}
using PhantomTrigger::NativeProfileDetail::CodeCheck;
inline constexpr CodeCheck profile[]{
    {"PlayerInfo.get_IsInEM3Eye differs",0xA0B6018,{0x00,0x60,0x46,0x39,0xc0,0x03,0x5f,0xd6,0x01,0x60,0x06,0x39,0xc0,0x03,0x5f,0xd6}},
    {"EM3EyesHUD.GetAccDistance differs",0xB1A2814,{0xe9,0x23,0xbd,0x6d,0xfe,0x0b,0x00,0xf9,0xf4,0x4f,0x02,0xa9,0x34,0x19,0x02,0xd0}}
};
inline void ClearCode(void* p,std::size_t bytes) noexcept {
    auto* begin=static_cast<char*>(p);
    __builtin___clear_cache(begin,begin+bytes);
}
inline bool WriteBranch(std::uintptr_t target,std::uint32_t expected,std::uint32_t replacement,std::size_t pageSize) noexcept {
    const auto page=target-(target%pageSize);
    auto* p=reinterpret_cast<void*>(page);
    if (::mprotect(p,pageSize,PROT_READ|PROT_WRITE|PROT_EXEC)!=0) return false;
    auto* instruction=reinterpret_cast<std::uint32_t*>(target);
    const bool changed=__atomic_compare_exchange_n(instruction,&expected,replacement,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
    if (changed) ClearCode(instruction,4);
    if (::mprotect(p,pageSize,PROT_READ|PROT_EXEC)==0) return changed;
    if (changed) {
        auto current=replacement;
        __atomic_compare_exchange_n(instruction,&current,expected,false,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
        ClearCode(instruction,4);
    }
    ::mprotect(p,pageSize,PROT_READ|PROT_EXEC);
    return false;
}
inline bool Install(std::uintptr_t base) noexcept {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    if (status.load()!=Status::Waiting) return status.load()==Status::Ready;
    if (!base || !NeedsProbe() || !license::Allows(license::Capability::Features)) return false;
    const char* failure=nullptr;
    if (!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,profile,2,failure)) {
        status.store(Status::Unavailable,std::memory_order_release);
        return false;
    }
    const long pageValue=::sysconf(_SC_PAGESIZE);
    if (pageValue<4096) {status=Status::Unavailable;return false;}
    const auto pageSize=static_cast<std::size_t>(pageValue);
    const auto eye=base+profile[0].rva, distance=base+profile[1].rva;
    std::uint32_t eyeBranch=0,distanceBranch=0,eyeBack=0,distanceBack=0;
    void* relay=MAP_FAILED;
    constexpr std::uintptr_t steps[]{0,0x200000,0x800000,0x1000000,0x2000000,0x4000000,0x6000000,0x7000000};
    for (auto step:steps) {
        for (int side:{1,-1}) {
            if (side<0 && step>eye) continue;
            if (side>0 && step>std::numeric_limits<std::uintptr_t>::max()-eye) continue;
            const auto hint=side>0?eye+step:eye-step;
            void* candidate=::mmap(reinterpret_cast<void*>(hint-hint%pageSize),pageSize,
                                   PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
            if (candidate==MAP_FAILED) continue;
            const auto addr=reinterpret_cast<std::uintptr_t>(candidate);
            if (BranchWord(eye,addr,eyeBranch)&&BranchWord(distance,addr+16,distanceBranch)&&
                BranchWord(addr+36,eye+4,eyeBack)&&BranchWord(addr+44,distance+4,distanceBack)) {
                relay=candidate;
                break;
            }
            ::munmap(candidate,pageSize);
        }
        if (relay!=MAP_FAILED) break;
    }
    if (relay==MAP_FAILED) {status=Status::Unavailable;return false;}
    auto* bytes=static_cast<unsigned char*>(relay);
    const auto put=[&](std::size_t off,auto value){std::memcpy(bytes+off,&value,sizeof(value));};
    const auto jump=[&](std::size_t off,std::uintptr_t target){
        put(off,std::uint32_t{0x58000051u});put(off+4,std::uint32_t{0xd61f0220u});put(off+8,target);
    };
    jump(0,reinterpret_cast<std::uintptr_t>(&EyeHook));
    jump(16,reinterpret_cast<std::uintptr_t>(&DistanceHook));
    std::uint32_t eyeOriginal=0,distanceOriginal=0;
    std::memcpy(&eyeOriginal,profile[0].expected.data(),4);
    std::memcpy(&distanceOriginal,profile[1].expected.data(),4);
    put(32,eyeOriginal);put(36,eyeBack);
    put(40,distanceOriginal);put(44,distanceBack);
    ClearCode(relay,48);
    if (::mprotect(relay,pageSize,PROT_READ|PROT_EXEC)!=0) {
        ::munmap(relay,pageSize);status=Status::Unavailable;return false;
    }
    originalEye.store(reinterpret_cast<Eye>(bytes+32),std::memory_order_release);
    originalDistance.store(reinterpret_cast<Distance>(bytes+40),std::memory_order_release);
    if (!WriteBranch(eye,eyeOriginal,eyeBranch,pageSize) ||
        !WriteBranch(distance,distanceOriginal,distanceBranch,pageSize)) {
        status.store(Status::Unavailable,std::memory_order_release);
        return false;
    }
    status.store(Status::Ready,std::memory_order_release);
    return true;
}
}
#else
namespace red_wallhack { inline bool Install(std::uintptr_t) noexcept { return false; } }
#endif
