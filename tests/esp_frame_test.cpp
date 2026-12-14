#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGui/imgui.h"
#include "ImGui/imgui_internal.h"
#include <string>
#include <cmath>
#include <algorithm>
#include "System/Core/FrameCache.h"
#include "IL2CppSDKGenerator/BasicStructs/Vector2.h"
#include "IL2CppSDKGenerator/BasicStructs/Vector3.hpp"
#include "IL2CppSDKGenerator/BasicStructs/Rect.h"
#include "Hacks/Feature/Init_Hacks.h"
#include <array>
#include <cassert>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
#include <limits>
#include <string>

ImFont* F50 = nullptr;
namespace font { ImFont* inter_semibold = nullptr; }
namespace license {
enum class Capability { Features };
bool allowed = true;
bool Allows(Capability) { return allowed; }
}
struct Counters {
    int matches = 0, locals = 0, positions = 0, heads = 0, cameras = 0, projections = 0;
    int aimLines = 0, vehicles = 0, boxes = 0, restores = 0, skeletons = 0, names = 0;
} calls;
int totalBots = 0, totalEnemies = 0;
constexpr std::uintptr_t Class_Pawn_m_HeadBone = 8, Class_Pawn_m_Mesh = 16;
constexpr std::uintptr_t Class_AttackableTarget_m_AttackableInfo = 24;
constexpr std::uintptr_t Class_AttackableTarget_m_Health = 0, Class_AttackableTarget_m_MaxHealth = 4;
struct Transform {};
struct String { std::string CString() { return "TEST"; } };
bool invalidPosition = false;
bool behindCamera = false;
float screenShiftX = 0.f, screenShiftY = 0.f;
struct Pawn {
    bool m_IsAlive() { return reinterpret_cast<unsigned char*>(this)[0] != 0; }
    bool m_IsBot() { return reinterpret_cast<unsigned char*>(this)[1] != 0; }
    Vector3 get_LastPawnPos() { ++calls.positions; return {1, 0, 10}; }
    Vector3 get_HeadPosition() {
        ++calls.heads;
        return {1, invalidPosition ? std::numeric_limits<float>::quiet_NaN() : 1.8f, 10};
    }
    String* get_PlayerName() { ++calls.names; return nullptr; }
};
template<class T> struct Array {
    int capacity = 512;
    std::array<T, 512> data{};
    int getLength() { return capacity; }
};
template<class T> struct List {
    Array<T>* items = nullptr;
    int count = 0;
    int getSize() { return count; }
    T* getItems() { return items->data.data(); }
};
Array<Pawn*> pawnArray;
List<Pawn*> pawnList{&pawnArray, 0};
struct BaseGame { List<Pawn*>* EnemyPawns() { return &pawnList; } } match;
using MatchGame = BaseGame;
namespace GamePlay {
BaseGame* get_MatchGame() { ++calls.matches; return &match; }
Pawn* get_LocalPawn() { ++calls.locals; return nullptr; }
}
namespace Tools {
inline thread_local npc_perf::ReadablePages pointerPages;
using PointerReadFrame = npc_perf::FrameScope<npc_perf::ReadablePages>;
bool IsPtrValid(const void* pointer) { return pointer != nullptr; }
}
struct Component {};
std::uintptr_t Class_Camera_get_main = 0, Class_Camera_WorldToScreenPoint = 0;
#include "production-camera.inc"
Camera camera;
Camera* ReadCamera() { ++calls.cameras; return &camera; }
Vector3 Project(Camera* selected, Vector3 position) {
    assert(selected == &camera);
    ++calls.projections;
    return {200 + position.x + screenShiftX, 100 + position.y * 100 + screenShiftY, behindCamera ? -1.f : 1.f};
}
void ApplySpeedhack() { ++calls.restores; }
void ApplyNoGravityRuntime() {}
Vector3 throwPosition{1, 1, 1};
Vector3 ReadThrowPosition(void*) { return throwPosition; }
std::uintptr_t getAbsoluteAddress(const char*, std::uintptr_t) {
    return reinterpret_cast<std::uintptr_t>(&ReadThrowPosition);
}
void DrawTextWithBorder1(ImDrawList*, const std::string&, Vector2, ImU32, ImU32, float) {}
#include "System/Hooks/ThrowableAlert.h"
void DrawAimLine(ImDrawList*, int, int) { ++calls.aimLines; Camera::get_main(); }
void DrawVehicleESP(ImDrawList*, int, int) { ++calls.vehicles; Camera::get_main(); }
void DrawWeaponItemESP(ImDrawList*, int, int, MatchGame*, Pawn*, Vector3) {}
int get_width() { return 1280; }
int get_height() { return 720; }
ImU32 ToColor(float*) { return IM_COL32_WHITE; }
#define DEG2RAD(x) ((x) * (IM_PI / 180.f))
void VectorAnglesRadar(Vector3&, Vector3&) {}
void RotateTriangle(std::array<Vector3, 3>&, float) {}
template<class... T> void AddSkeletonToDrawESP(T...) { ++calls.skeletons; }
template<class... T> void DrawBRClassEsp(T...) {}
template<class... T> void DrawArmorEsp(T...) {}
template<class... T> void DrawEspVerticalHealthBar(T...) {}
template<class... T> void DrawEspBoxFilled(T...) { ++calls.boxes; }
template<class... T> void DrawEspBoxOutline(T...) { ++calls.boxes; }
template<class... T> void DrawEsp3DBox(T...) { ++calls.boxes; }
template<class... T> void DrawEspBoxCorner(T...) { ++calls.boxes; }
template<class... T> void DrawEspCylinder(T...) {}
template<class... T> void DrawEspSignal(T...) {}
#include "production-esp.inc"

int Frame() {
    calls = {};
    ImGui::NewFrame();
    auto* draw = ImGui::GetBackgroundDrawList();
    DrawESP(draw, 1280, 720, 320);
    const int vertices = draw->VtxBuffer.Size;
    ImGui::Render();
    return vertices;
}

int main() {
    static_assert(sizeof(Pawn) == 1);
    Class_Camera_get_main = reinterpret_cast<std::uintptr_t>(&ReadCamera);
    Class_Camera_WorldToScreenPoint = reinterpret_cast<std::uintptr_t>(&Project);
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {1280, 720};
    io.DeltaTime = 1.f / 60;
    io.Fonts->AddFontDefault();
    unsigned char* pixels; int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    alignas(8) std::array<std::array<unsigned char, 32>, 512> storage{};
    for (int i = 0; i < 512; ++i) {
        storage[i][0] = 1;
        storage[i][1] = i % 2;
        pawnArray.data[i] = reinterpret_cast<Pawn*>(storage[i].data());
    }
    Config = {};
    Frame();
    assert(calls.matches == 0 && calls.locals == 0 && calls.cameras == 0 && calls.restores == 1);
    Config.ESPMenu.Count = true;
    for (int count : {0, 1, 10, 100, 512}) {
        pawnList.count = count;
        Frame();
        assert(totalBots == count / 2 && totalEnemies == count - count / 2);
        assert(calls.heads == 0 && calls.projections == 0 && calls.cameras == 0);
    }
    Config.Aim.Cross = 100;
    Config.ESPMenu.ShowFov = Config.ESPMenu.Aimline = Config.ESPMenu.Vehicle = true;
    int fovVertices = 0;
    for (int count : {0, 1, 10, 100}) {
        pawnList.count = count;
        const int vertices = Frame();
        if (!fovVertices) fovVertices = vertices;
        assert(vertices == fovVertices && vertices > 0);
        assert(calls.aimLines == 1 && calls.vehicles == 1 && calls.cameras == 1);
    }
    Config = {};
    Config.ESPMenu.Box = true;
    for (auto& bytes : storage) {
        Transform* transform = reinterpret_cast<Transform*>(bytes.data());
        std::memcpy(bytes.data() + 8, &transform, sizeof(transform));
        std::memcpy(bytes.data() + 16, &transform, sizeof(transform));
    }
    pawnList.count = 100;
    Frame();
    assert(calls.boxes == 100 && calls.projections == 200 && calls.cameras == 1);
    Config.ESPMenu.Skeleton = Config.ESPMenu.Name = Config.ESPMenu.Count = true;
    Frame();
    assert(calls.skeletons == 100 && calls.names == 50 && totalEnemies + totalBots == 100);
    for (const auto shift : {ImVec2{-5000,0}, ImVec2{5000,0}, ImVec2{0,-5000}, ImVec2{0,5000}}) {
        screenShiftX = shift.x; screenShiftY = shift.y;
        Frame();
        assert(calls.boxes == 0 && calls.skeletons == 0 && calls.names == 0 && totalEnemies + totalBots == 100);
    }
    // Offscreen snaplines still reach into the viewport; their endpoint is
    // clipped by ImGui while the expensive labels and bones remain culled.
    screenShiftX = 5000; screenShiftY = 0;
    Config.ESPMenu.isPlayerLine = true;
    Config.ESPMenu.Target = LineTarget::Center;
    Frame();
    assert(ImGui::GetBackgroundDrawList()->VtxBuffer.Size > 0 && calls.skeletons == 0);
    Config.ESPMenu.isPlayerLine = false;
    screenShiftX = screenShiftY = 0;
    behindCamera = true;
    Frame();
    assert(calls.projections == 100 && calls.positions == 0 && calls.boxes == 0 && calls.skeletons == 0);
    behindCamera = false;
    Config.ESPMenu.Skeleton = Config.ESPMenu.Name = Config.ESPMenu.Count = false;
    invalidPosition = true;
    Frame();
    assert(calls.boxes == 0 && calls.projections == 0);
    invalidPosition = false;
    pawnList.count = 513;
    Frame();
    assert(calls.heads == 0 && calls.boxes == 0);
    pawnList.count = 100;
    pawnArray.capacity = 10;
    Frame();
    assert(calls.heads == 0 && calls.boxes == 0);
    license::allowed = false;
    Frame();
    assert(calls.matches == 0 && totalEnemies == 0 && totalBots == 0 && calls.restores == 1);
    license::allowed = true;
    Config = {};
    alignas(8) std::array<std::array<unsigned char, 0x210>, 257> projectiles{};
    for (auto& projectile : projectiles) {
        const float radius = 4;
        std::memcpy(projectile.data() + ThrowAlertCfg::LethalRadius, &radius, sizeof(radius));
    }
    Frame();
    TrackThrowable(projectiles[0].data());
    assert(g_Throws.empty());
    Config.ESPMenu.GrenadeWarn = true;
    Frame();
    for (int i = 0; i < 120; ++i) {
        throwPosition = {1.f + i, 1, 1};
        TrackThrowable(projectiles[0].data());
    }
    auto& trail = g_Throws.at(reinterpret_cast<std::uintptr_t>(projectiles[0].data()));
    assert(trail.pathCount == 80);
    assert(trail.path[trail.pathHead].x == 41);
    assert(trail.path[(trail.pathHead + 79) % 80].x == 120);
    for (auto& projectile : projectiles) TrackThrowable(projectile.data());
    assert(g_Throws.size() == kMaxTrackedThrows);
    assert(g_Throws.count(reinterpret_cast<std::uintptr_t>(projectiles[0].data())) == 0);
    assert(g_Throws.count(reinterpret_cast<std::uintptr_t>(projectiles[256].data())) == 1);
    UpdateThrowableTracking(false);
    assert(g_Throws.empty());
    throwPosition = {1, 1, 1};
    UpdateThrowableTracking(true);
    std::thread updates([&] {
        for (int i = 0; i < 2000; ++i) TrackThrowable(projectiles[i % projectiles.size()].data());
    });
    for (int i = 0; i < 20; ++i) Frame();
    updates.join();
    Config.ESPMenu.GrenadeWarn = false;
    Frame();
    assert(g_Throws.empty() && !g_ThrowTracking.load());
    ImGui::DestroyContext();
    std::puts("ESP production frame: disabled/count-only paths, 0/1/10/100/512 pawns, offscreen names/bones/styles culled with counts/snaplines preserved, behind-camera early exit, one camera lookup, optional health, invalid geometry, bounded circular throwable trails and concurrent snapshots passed");
}
