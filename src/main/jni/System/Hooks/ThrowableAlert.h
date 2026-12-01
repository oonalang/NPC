#pragma once

#include <cstdint>
#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace ThrowAlertCfg {
    constexpr uintptr_t PosRva = 0xB4724B4;
    constexpr uintptr_t TickRva = 0xB48214C;
    constexpr uintptr_t Exploded = 0xA1;
    constexpr uintptr_t DamageRadius = 0xA8;
    constexpr uintptr_t ItemId = 0xE4;
    constexpr uintptr_t LethalRadius = 0x200;
    constexpr float MaxDist = 70.0f;
    constexpr float WarnDist = 35.0f;
}

struct ThrowInfo {
    std::array<Vector3, 80> path;
    std::size_t pathHead = 0;
    std::size_t pathCount = 0;
    Vector3 pos;
    float radius;
    int itemId;
    uint64_t seen;
};

inline void (*orig_WeaponProjectileTick)(void*, float) = nullptr;
inline std::unordered_map<uintptr_t, ThrowInfo> g_Throws;
inline uint64_t g_ThrowSeen = 0;
inline std::mutex g_ThrowsMutex;
inline std::atomic<bool> g_ThrowTracking{false};
inline constexpr std::size_t kMaxTrackedThrows = 256;

inline void UpdateThrowableTracking(bool enabled)
{
    const bool previous = g_ThrowTracking.exchange(enabled, std::memory_order_relaxed);
    if (previous && !enabled) {
        std::lock_guard<std::mutex> lock(g_ThrowsMutex);
        g_Throws.clear();
        g_ThrowSeen = 0;
    }
}

inline bool ThrowAlertOn()
{
    return Config.ESPMenu.GrenadeWarn;
}

inline const char* ThrowName(int itemId)
{
    return itemId > 0 ? "THROWABLE" : "PROJECTILE";
}

inline Vector3 GetThrowPos(void* proj)
{
    using Fn = Vector3 (*)(void*);
    static Fn fn = (Fn)getAbsoluteAddress("libunity.so", ThrowAlertCfg::PosRva);
    return fn ? fn(proj) : Vector3::zero();
}

inline void TrackThrowable(void* proj)
{
    if (!g_ThrowTracking.load(std::memory_order_relaxed) || !Tools::IsPtrValid(proj))
        return;

    bool exploded = *(bool*)((uintptr_t)proj + ThrowAlertCfg::Exploded);
    if (exploded) {
        std::lock_guard<std::mutex> lock(g_ThrowsMutex);
        g_Throws.erase((uintptr_t)proj);
        return;
    }

    float radius = *(float*)((uintptr_t)proj + ThrowAlertCfg::LethalRadius);
    if (radius <= 0.25f)
        radius = *(float*)((uintptr_t)proj + ThrowAlertCfg::DamageRadius);
    if (!std::isfinite(radius) || radius <= 0.25f || radius > 80.0f)
        return;

    Vector3 pos = GetThrowPos(proj);
    if (pos == Vector3::zero() || !std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z))
        return;

    std::lock_guard<std::mutex> lock(g_ThrowsMutex);
    if (!g_ThrowTracking.load(std::memory_order_relaxed)) return;
    if (g_Throws.size() >= kMaxTrackedThrows && g_Throws.find((uintptr_t)proj) == g_Throws.end()) {
        const auto oldest = std::min_element(g_Throws.begin(), g_Throws.end(),
            [](const auto& a, const auto& b) { return a.second.seen < b.second.seen; });
        g_Throws.erase(oldest);
    }
    ThrowInfo& info = g_Throws[(uintptr_t)proj];
    info.pos = pos;
    info.radius = radius;
    info.itemId = *(int*)((uintptr_t)proj + ThrowAlertCfg::ItemId);
    info.seen = ++g_ThrowSeen;

    const auto last = (info.pathHead + info.pathCount + info.path.size() - 1) % info.path.size();
    if (info.pathCount == 0 || Vector3::Distance(info.path[last], pos) > 0.25f) {
        info.path[(info.pathHead + info.pathCount) % info.path.size()] = pos;
        if (info.pathCount < info.path.size()) ++info.pathCount;
        else info.pathHead = (info.pathHead + 1) % info.path.size();
    }
}

inline bool ThrowToScreen(Camera* cam, const Vector3& world, int height, ImVec2& out)
{
    Vector3 screen = Camera::WorldToScreenPoint(cam, world);
    if (screen.z <= 0.01f)
        return false;
    out = ImVec2(screen.x, height - screen.y);
    return true;
}

inline void DrawThrowRadius(ImDrawList* draw, Camera* cam, const Vector3& center, float radius, int height)
{
    constexpr int segs = 56;
    std::array<ImVec2, segs> ring;

    float r = ImClamp(radius, 1.0f, 18.0f);
    for (int i = 0; i < segs; ++i) {
        float a = (2.0f * IM_PI * i) / segs;
        ImVec2 p;
        if (!ThrowToScreen(cam, Vector3(center.x + cosf(a) * r, center.y + 0.04f, center.z + sinf(a) * r), height, p))
            return;
        ring[i] = p;
    }

    draw->AddConvexPolyFilled(ring.data(), (int)ring.size(), IM_COL32(255, 72, 56, 28));
    draw->AddPolyline(ring.data(), (int)ring.size(), IM_COL32(255, 72, 56, 210), true, 2.0f);
}

inline void DrawThrowableAlert(ImDrawList* draw, int width, int height, const Vector3& localPos)
{
    if (!ThrowAlertOn())
        return;

    Camera* cam = Camera::get_main();
    if (!cam)
        return;

    static thread_local std::vector<ThrowInfo> snapshot;
    std::size_t snapshotCount = 0;
    {
        std::lock_guard<std::mutex> lock(g_ThrowsMutex);
        for (auto it = g_Throws.begin(); it != g_Throws.end();) {
            if (g_ThrowSeen > it->second.seen + 360) {
                it = g_Throws.erase(it);
                continue;
            }
            if (Vector3::Distance(localPos, it->second.pos) <= ThrowAlertCfg::MaxDist) {
                if (snapshotCount == snapshot.size()) snapshot.emplace_back();
                snapshot[snapshotCount++] = it->second;
            }
            ++it;
        }
    }
    for (std::size_t index = 0; index < snapshotCount; ++index) {
        const ThrowInfo& info = snapshot[index];
        const float dist = Vector3::Distance(localPos, info.pos);
        for (std::size_t i = 1; i < info.pathCount; ++i) {
            ImVec2 a, b;
            const auto& from = info.path[(info.pathHead + i - 1) % info.path.size()];
            const auto& to = info.path[(info.pathHead + i) % info.path.size()];
            if (ThrowToScreen(cam, from, height, a) && ThrowToScreen(cam, to, height, b))
                draw->AddLine(a, b, IM_COL32(255, 255, 255, 210), 2.0f);
        }

        ImVec2 pos;
        if (ThrowToScreen(cam, info.pos, height, pos)) {
            DrawThrowRadius(draw, cam, info.pos, info.radius, height);
            char text[64];
            snprintf(text, sizeof(text), "%s | %dm", ThrowName(info.itemId), (int)dist);
            DrawTextWithBorder1(draw, text, {pos.x - 36.0f, pos.y - 18.0f}, IM_COL32(255, 226, 64, 255), IM_COL32(0, 0, 0, 255), 18.0f);

            if (dist <= ThrowAlertCfg::WarnDist) {
                DrawTextWithBorder1(draw, "THROWABLE WARNING..!", {(float)width * 0.5f - 120.0f, 125.0f}, IM_COL32(255, 255, 255, 255), IM_COL32(0, 0, 0, 255), 22.0f);
            }
        }

    }
}

inline void hook_WeaponProjectileTick(void* instance, float deltaTime)
{
    if (orig_WeaponProjectileTick)
        orig_WeaponProjectileTick(instance, deltaTime);
    TrackThrowable(instance);
}