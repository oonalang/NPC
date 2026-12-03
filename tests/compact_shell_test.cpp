#define IMGUI_DEFINE_MATH_OPERATORS
#define CLAY_CPU_PREVIEW
#include "../src/main/jni/System/UI/CompactShell.h"
#include <cassert>
#include <cstdio>

ImFont* F50 = nullptr;
ImFont* F107 = nullptr;
float menu[4]{.72f, .73f, .96f, 1.f};
namespace font {ImFont* inter_semibold = nullptr; ImFont* inter_title = nullptr; ImFont* icomoon_page = nullptr;}

int page = 1;
bool collapsed = false;
ImVec2 display{960, 640}, position{12, 12};

void Frame() {
    auto& io = ImGui::GetIO(); io.DisplaySize = display;
    ImGui::NewFrame(); custom::UpdateTouchScroll();
    main_runtime_theme::ApplyThemeState();
    ImGui::SetNextWindowPos(position); ImGui::SetNextWindowSize(compact_ui::WindowSize(display));
    ImGui::Begin("Compact shell", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove);
    const auto shell = compact_ui::Draw(page);
    collapsed = shell.collapse;
    position = ImGui::GetWindowPos();
    const auto end = position + ImGui::GetWindowSize();
    assert(shell.contentMin.x >= position.x && shell.contentMin.y >= position.y);
    assert(shell.contentMin.x + shell.contentSize.x <= end.x);
    assert(shell.contentMin.y + shell.contentSize.y <= end.y);
    ImGui::End(); ImGui::Render();
    assert(GImGui->StyleVarStack.Size == 0 && GImGui->ColorStack.Size == 0);
}

void Touch(ImVec2 point) {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(point.x, point.y); Frame();
    io.AddMouseButtonEvent(0, true); Frame();
    io.AddMouseButtonEvent(0, false); Frame();
}

int main() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.DeltaTime = 1.f / 60.f;
    io.Fonts->AddFontDefault(); io.Fonts->Build();
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    for (const auto viewport : {ImVec2(960, 640), ImVec2(640, 360), ImVec2(360, 640)}) {
        display = viewport; position = {12, 12}; Frame(); Frame();
        const float row = ImMin(42.f, (compact_ui::WindowSize(display).y - 70.f) / 7.f);
        for (int i = 0; i < 7; ++i) {
            Touch(position + ImVec2(23, 45.f + (i + .5f) * row - 1.5f));
            assert(page == i + 1);
        }
    }
    display = {960, 640}; position = {12, 12}; Frame(); Frame();
    Touch(position + ImVec2(220, 19)); assert(page == 2);
    Touch(position + ImVec2(740, 19)); assert(page == 7);
    page = 5;
    io.AddMousePosEvent(position.x + 23, position.y + 64); Frame();
    io.AddMouseButtonEvent(0, true); Frame();
    io.AddMousePosEvent(position.x + 23, position.y + 130); Frame();
    io.AddMouseButtonEvent(0, false); Frame(); assert(page == 5);
    Touch(position + ImVec2(21, 496)); Frame();
    assert(std::fabs(c::accent.x - 122.f / 255.f) < .001f);
    assert(std::fabs(c::accent.y - 224.f / 255.f) < .001f);
    Touch(position + ImVec2(861, 19)); assert(collapsed);
    Frame(); assert(!collapsed);
    const auto original = position;
    io.AddMousePosEvent(position.x + 23, position.y + 19); Frame();
    io.AddMouseButtonEvent(0, true); Frame();
    io.AddMousePosEvent(position.x + 53, position.y + 39); Frame();
    io.AddMouseButtonEvent(0, false); Frame();
    assert(position.x > original.x + 20.f && position.y > original.y + 10.f);
    ImGui::DestroyContext();
    std::puts("Compact shell: all seven pages, narrow/landscape bounds, top tabs, canceled touch pans, Velocity accent selection, collapse and header dragging passed");
}
