#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <unordered_map>

#include "EnemyPrediction.h"
#include "LauncherPrediction.h"
#include "../XPremium/Skeleton.h"
#include "../../Runtime/ManagedRead.h"

// Draws a translucent ghost body (box + skeleton) at the enemy's predicted
// position. The current position stays unchanged. The ghost moves ahead of the
// enemy so the user can aim where the enemy will be. This is an ESP-only
// overlay; it does not fire or move the aim.
namespace prediction_esp {

inline constexpr std::size_t kMaxTrackedPawns = 1024;
inline constexpr std::uint64_t kTrackerLifetimeMs = 2000;

inline std::unordered_map<std::uintptr_t, enemy_prediction::Tracker>& Trackers() {
    static std::unordered_map<std::uintptr_t, enemy_prediction::Tracker> trackers;
    return trackers;
}

inline std::uint64_t& LastCleanupMs() {
    static std::uint64_t lastCleanupMs = 0;
    return lastCleanupMs;
}

inline void Cleanup(std::uint64_t nowMs) {
    std::uint64_t& last = LastCleanupMs();
    if (last != 0 && nowMs >= last && nowMs - last < kTrackerLifetimeMs) return;
    auto& trackers = Trackers();
    for (auto it = trackers.begin(); it != trackers.end();) {
        const auto& tracker = it->second;
        if (tracker.hasRoot && nowMs > tracker.lastMs &&
            nowMs - tracker.lastMs > kTrackerLifetimeMs)
            it = trackers.erase(it);
        else
            ++it;
    }
    last = nowMs;
}

inline bool ReadPawnVelocity(Pawn* pawn, Vector3& velocity) {
    velocity = Vector3::zero();
    if (!pawn) return false;
    const auto address = reinterpret_cast<std::uintptr_t>(pawn);
    if (!managed_read::Read(address, launcher_prediction::kPawnVelocityOffset, velocity))
        return false;
    return launcher_prediction::UsableTargetVelocity(velocity, false);
}

} // namespace prediction_esp

inline void DrawPredictionESP(ImDrawList* draw, Pawn* pawn, Camera* mainCamera,
                              const Vector3& headPosition, const Vector3& rootPosition,
                              bool isBot, float boxThickness, int screenHeight) {
    if (!draw || !pawn || !mainCamera) return;
    if (!Config.ESPMenu.Prediction) return;
    if (!enemy_prediction::Finite(headPosition) || !enemy_prediction::Finite(rootPosition)) return;

    const std::uint64_t nowMs = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    prediction_esp::Cleanup(nowMs);

    auto& trackers = prediction_esp::Trackers();
    if (trackers.size() > prediction_esp::kMaxTrackedPawns) trackers.clear();
    const auto key = reinterpret_cast<std::uintptr_t>(pawn);
    auto& tracker = trackers[key];

    Vector3 rawVelocity;
    const bool hasRawVelocity = prediction_esp::ReadPawnVelocity(pawn, rawVelocity);
    Vector3 velocity;
    if (!enemy_prediction::UpdateTracker(tracker, rootPosition, hasRawVelocity,
            rawVelocity, nowMs, velocity))
        return;

    Vector3 delta;
    if (!enemy_prediction::PredictDelta(velocity, Config.ESPMenu.PredictionTime, delta))
        return;

    const Vector3 predictedRoot(rootPosition.x + delta.x, rootPosition.y + delta.y, rootPosition.z + delta.z);
    const Vector3 predictedHead(headPosition.x + delta.x, headPosition.y + delta.y, headPosition.z + delta.z);
    if (!enemy_prediction::Finite(predictedRoot) || !enemy_prediction::Finite(predictedHead)) return;

    const Vector3 rootScreen = Camera::WorldToScreenPoint(mainCamera, rootPosition);
    const Vector3 predictedRootScreen = Camera::WorldToScreenPoint(mainCamera, predictedRoot);
    const Vector3 predictedHeadScreen = Camera::WorldToScreenPoint(mainCamera, predictedHead);
    if (!enemy_prediction::Finite(rootScreen) || !enemy_prediction::Finite(predictedRootScreen) ||
        !enemy_prediction::Finite(predictedHeadScreen))
        return;
    if (predictedRootScreen.z <= 0.01f || predictedHeadScreen.z <= 0.01f) return;

    const float height = std::abs(predictedHeadScreen.y - predictedRootScreen.y);
    const float width = height * 0.65f;
    if (!std::isfinite(height) || !std::isfinite(width) || height < 4.0f ||
        height > static_cast<float>(screenHeight) * 0.9f || width < 2.0f)
        return;

    const ImU32 ghostFill = IM_COL32(0, 235, 255, 36);
    const ImU32 ghostLine = IM_COL32(0, 235, 255, 185);
    const ImU32 skeletonColor = IM_COL32(0, 235, 255, 225);
    const ImU32 trailColor = IM_COL32(0, 235, 255, 110);

    const float left = predictedRootScreen.x - width * 0.5f;
    const float top = static_cast<float>(screenHeight) - predictedHeadScreen.y;

    // Chams-like ghost silhouette.
    draw->AddRectFilled(ImVec2(left, top), ImVec2(left + width, top + height), ghostFill);
    draw->AddRect(ImVec2(left, top), ImVec2(left + width, top + height), ghostLine, 0.0f, 0,
        std::max(1.0f, boxThickness * 0.8f));

    const float skeletonThickness = std::max(1.0f, isBot ? Config.BskelLine : Config.PskelLine);
    DrawBoneMapSkeletonAt(draw, pawn, delta, skeletonColor, skeletonThickness, screenHeight);

    // Direction line from the current feet to the predicted feet.
    if (rootScreen.z > 0.01f) {
        draw->AddLine(
            ImVec2(rootScreen.x, static_cast<float>(screenHeight) - rootScreen.y),
            ImVec2(predictedRootScreen.x, static_cast<float>(screenHeight) - predictedRootScreen.y),
            trailColor, 1.2f);
    }
    draw->AddCircleFilled(
        ImVec2(predictedHeadScreen.x, static_cast<float>(screenHeight) - predictedHeadScreen.y),
        std::max(2.0f, height * 0.025f), skeletonColor);
}
