#include "app/gui.h"
#include "app/config_service.h"
#include "helpers/fonts.h"
#include "helpers/dropdown.h"
#include "helpers/widgets.h"
#include "theme/layout.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef YHANA_GPU_TEST
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include "imgui_impl_opengl3.h"
#endif

namespace {
std::size_t allocations = 0;
int peakVertices = 0, peakCommands = 0;
float scale = 1.f;
int width = 1280, height = 720;
bool controls = false;
aimbot_page::state controlState;

void* allocate(std::size_t size, void*) { ++allocations; return std::malloc(size); }
void release(void* pointer, void*) { std::free(pointer); }

void resize(int w, int h) {
    width = w;
    height = h;
    scale = std::max(.1f, std::min((width - 16.f) / 920.f, (height - 16.f) / 600.f));
    ImGui::GetIO().DisplaySize = {width / scale, height / scale};
    ImGui::GetIO().DisplayFramebufferScale = {scale, scale};
}

void frame() {
#ifdef YHANA_GPU_TEST
    ImGui_ImplOpenGL3_NewFrame();
#endif
    ImGui::GetIO().DeltaTime = 1.f / 30.f;
    ImGui::NewFrame();
    if (controls) {
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize({920, 600});
        ImGui::Begin("##control_fixture", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings);
        aimbot_page::render({{0, 0}, {920, 600}}, controlState);
        ImGui::End();
        dropdown::render();
        widgets::finish_touch_frame();
    } else gui::render();
    ImGui::Render();
    const auto* data = ImGui::GetDrawData();
    assert(data->Valid);
    assert(GImGui->StyleVarStack.Size == 0 && GImGui->ColorStack.Size == 0);
    int commands = 0;
    for (const auto* list : data->CmdLists) {
        commands += list->CmdBuffer.Size;
        for (const auto& vertex : list->VtxBuffer) {
            assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
        }
        for (const auto& command : list->CmdBuffer) {
            assert(command.UserCallback == nullptr);
            assert(command.IdxOffset + command.ElemCount <= unsigned(list->IdxBuffer.Size));
            for (unsigned index = command.IdxOffset; index < command.IdxOffset + command.ElemCount; ++index) {
                assert(unsigned(list->IdxBuffer[index]) + command.VtxOffset < unsigned(list->VtxBuffer.Size));
            }
        }
    }
    peakVertices = std::max(peakVertices, data->TotalVtxCount);
    peakCommands = std::max(peakCommands, commands);
#ifdef YHANA_GPU_TEST
    glViewport(0, 0, width, height);
    glClearColor(.063f, .063f, .082f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    assert(glGetError() == GL_NO_ERROR);
#endif
}

void settle(int count = 40) { for (int index = 0; index < count; ++index) frame(); }

ImGuiWindow* menu() {
    auto* window = ImGui::FindWindowByName("##kestrel-menu");
    assert(window && window->Active);
    return window;
}

int page() {
    auto* window = menu();
    return window->StateStorage.GetInt(ImHashStr("fade-value", 0, window->GetID("page-fade")), -1);
}

void tap(ImVec2 point) {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(point.x, point.y);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    frame();
    frame();
}

void navigate(int target) {
    const auto position = menu()->Pos;
    tap(position + ImVec2(layout::rail_w * .5f,
        layout::rail_w + 14.f + layout::rail_button * .5f + target * (layout::rail_button + layout::rail_gap)));
    settle();
    if (page() != target) {
        std::fprintf(stderr, "Navigation target %d, actual %d, window %.1f %.1f, viewport %.1f %.1f\n",
            target, page(), menu()->Pos.x, menu()->Pos.y,
            ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
    }
    assert(page() == target);
}

#ifdef YHANA_GPU_TEST
void capture(const std::filesystem::path& path) {
    std::vector<unsigned char> pixels(width * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    assert(glGetError() == GL_NO_ERROR);
    std::ofstream output(path, std::ios::binary);
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) for (int x = 0; x < width; ++x) {
        output.write(reinterpret_cast<const char*>(&pixels[(y * width + x) * 4]), 3);
    }
    assert(output.good());
}
#endif

void initialize() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_IsTouchScreen;
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
#ifdef YHANA_GPU_TEST
    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
#endif
    gui::initialize();
    io.FontDefault = fonts::body();
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    io.Fonts->GetTexDataAsAlpha8(&pixels, &w, &h);
    assert(pixels && w * h <= 1024 * 1024);
    std::printf("Font atlas %dx%d, R8 payload %d bytes; icon atlas 65536 bytes\n", w, h, w * h);
#ifndef YHANA_GPU_TEST
    io.Fonts->SetTexID(2);
#endif
    resize(1280, 720);
    settle();
}

void shutdown() {
    gui::shutdown();
#ifdef YHANA_GPU_TEST
    ImGui_ImplOpenGL3_Shutdown();
#endif
    ImGui::DestroyContext();
}
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    (void)argc;
    (void)argv;
#ifdef YHANA_GPU_TEST
    auto getPlatformDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    assert(getPlatformDisplay);
    EGLDisplay display = getPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    EGLint major, minor;
    assert(eglInitialize(display, &major, &minor) && eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint configAttributes[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint count;
    assert(eglChooseConfig(display, configAttributes, &config, 1, &count) && count > 0);
    const EGLint surfaceAttributes[] = {EGL_WIDTH, 1920, EGL_HEIGHT, 1280, EGL_NONE};
    EGLSurface surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
    const EGLint contextAttributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    assert(surface != EGL_NO_SURFACE && context != EGL_NO_CONTEXT);
    assert(eglMakeCurrent(display, surface, surface, context));
    std::printf("GLES %s\n", glGetString(GL_VERSION));
    const std::filesystem::path output = argc > 1 ? argv[1] : "/tmp/yhana-preview-frames";
    std::filesystem::create_directories(output);
#endif
    ImGui::SetAllocatorFunctions(allocate, release);
    initialize();
    const char* names[] = {"aimbot", "visuals", "misc", "skins", "configs", "settings"};
    for (int target = 0; target < 6; ++target) {
        navigate(target);
#ifdef YHANA_GPU_TEST
        capture(output / (std::string(names[target]) + ".ppm"));
#else
        (void)names;
#endif
    }
    for (const auto size : {ImVec2(640, 360), ImVec2(960, 540), ImVec2(1920, 1080), ImVec2(720, 1280), ImVec2(1280, 360)}) {
        resize(int(size.x), int(size.y));
        settle(2);
        for (int target = 0; target < 6; ++target) {
            navigate(target);
            const auto* window = menu();
            assert(window->Pos.x >= 0 && window->Pos.y >= 0);
            assert(window->Pos.x + window->Size.x <= ImGui::GetIO().DisplaySize.x + 1.f);
            assert(window->Pos.y + window->Size.y <= ImGui::GetIO().DisplaySize.y + 1.f);
        }
    }
    resize(1280, 720);
    settle();
    navigate(4);
    auto* window = menu();
    const auto item = window->Pos + ImVec2(layout::rail_w * .5f,
        layout::rail_w + 14.f + layout::rail_button * .5f);
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(item.x, item.y); frame();
    io.AddMouseButtonEvent(0, true); frame();
    gui::cancel_touch();
    io.AddMouseButtonEvent(0, false); frame(); settle();
    assert(page() == 4);
    tap(item);
    settle();
    assert(page() == 0);
    gui::toggle();
    settle(100);
    assert(!gui::visible());
    gui::toggle();
    settle(100);
    assert(gui::visible());

    controls = true;
    settle(5);
    const float contentStart = layout::header_h + layout::card_title_h + 6.f;
    tap({150, contentStart + layout::row_h * 1.5f});
    assert(dropdown::is_open());
    settle(10);
    tap({350, 252});
    assert(!dropdown::is_open() && controlState.legit.target == 1);
    const ImVec2 toggle(100, contentStart + layout::row_h * 2.5f);
    const bool beforeToggle = controlState.legit.visible_only;
    tap(toggle);
    assert(controlState.legit.visible_only != beforeToggle);
    io.AddMousePosEvent(toggle.x, toggle.y); frame();
    io.AddMouseButtonEvent(0, true); frame();
    io.AddMousePosEvent(toggle.x, toggle.y + 60); frame();
    io.AddMousePosEvent(toggle.x, toggle.y); frame();
    io.AddMouseButtonEvent(0, false); frame();
    assert(controlState.legit.visible_only != beforeToggle);
    tap({150, contentStart + layout::row_h * .5f});
    assert(widgets::is_listening());
    io.AddKeyEvent(ImGuiKey_K, true); frame();
    io.AddKeyEvent(ImGuiKey_K, false); frame();
    assert(!widgets::is_listening() && controlState.legit.key == ImGuiKey_K);
    controls = false;
    settle(5);
    std::puts("Touch dropdown selection, toggle taps/drag rejection and hardware key binding passed");

    std::vector<double> times;
    times.reserve(600);
    settle(100);
    const auto baseline = allocations;
    for (int index = 0; index < 600; ++index) {
        const auto start = std::chrono::steady_clock::now();
        frame();
        times.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count());
    }
    const auto warmAllocations = allocations - baseline;
    assert(warmAllocations == 0);
    std::sort(times.begin(), times.end());
    std::printf("All six pages fit six viewports, navigation/cancel/hide/reopen passed\n");
    std::printf("Peak %d vertices / %d draw commands; %zu warm ImGui allocations across 600 frames\n",
        peakVertices, peakCommands, warmAllocations);
    std::printf("Host frame median %.3f us, p95 %.3f us (includes validation%s)\n",
        times[300], times[570],
#ifdef YHANA_GPU_TEST
        " and software GLES submission"
#else
        ""
#endif
    );
    config_service::features local;
    const auto existingConfigs = config_service::entries().size();
    config_service::handle({configs_page::action::create, -1, "resume-test"}, local);
    assert(config_service::entries().size() == existingConfigs + 1);
    shutdown();
#ifdef YHANA_GPU_TEST
    assert(eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT));
    assert(eglDestroyContext(display, context));
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    assert(context != EGL_NO_CONTEXT && eglMakeCurrent(display, surface, surface, context));
#endif
    initialize();
    assert(config_service::entries().size() == existingConfigs + 1);
    navigate(2);
    shutdown();
    std::puts("ImGui/resource recreation passed");
#ifdef YHANA_GPU_TEST
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display, context);
    eglDestroySurface(display, surface);
    eglTerminate(display);
#endif
}
