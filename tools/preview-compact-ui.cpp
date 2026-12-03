#define IMGUI_DEFINE_MATH_OPERATORS
#include "../tests/memory_test_fixture.h"
#include "../src/main/jni/System/UI/CompactShell.h"
#include "../src/main/jni/System/UI/MemoryTab.h"
#include "../src/main/jni/ImGui/imgui_impl_opengl3.h"
#include "../src/main/jni/Fonts/fonts.h"
#include "../src/main/jni/Fonts/Iconcpp.h"
#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <vector>

ImFont* F50 = nullptr;
ImFont* F107 = nullptr;
float menu[4]{.72f, .73f, .96f, 1.f};
namespace font {ImFont* inter_semibold = nullptr; ImFont* inter_title = nullptr; ImFont* icomoon_page = nullptr;}

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::filesystem::path output(argv[1]);
    std::filesystem::create_directories(output);
    auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    assert(getDisplay);
    const auto display = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    EGLint major, minor;
    assert(eglInitialize(display, &major, &minor) && eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint attrs[]{EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config; EGLint count;
    assert(eglChooseConfig(display, attrs, &config, 1, &count) && count);
    const EGLint contextAttrs[]{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    const auto context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttrs);
    const EGLint surfaceAttrs[]{EGL_WIDTH, 1280, EGL_HEIGHT, 720, EGL_NONE};
    const auto surface = eglCreatePbufferSurface(display, config, surfaceAttrs);
    assert(context != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE);
    assert(eglMakeCurrent(display, surface, surface, context));
    ImGui::CreateContext();
    auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.DeltaTime = 1.f / 60.f;
    ImFontConfig textConfig; textConfig.FontDataOwnedByAtlas = false; textConfig.PixelSnapH = true;
    font::inter_semibold = io.Fonts->AddFontFromMemoryTTF(inter_semibold, sizeof(inter_semibold), 16.f, &textConfig);
    io.FontDefault = font::inter_semibold;
    const ImWchar ranges[]{0xe000, 0xf8ff, 0};
    F107 = io.Fonts->AddFontFromMemoryCompressedTTF(font_awesome_data1, font_awesome_size1, 18.f, nullptr, ranges);
    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
    pickup::available = slide_fatigue::available = true;
    Config.ExtraMenu.NoCrouch = Config.ExtraMenu.NoSlideFatigue = Config.ExtraMenu.NoSprintFire = true;
    Config.ExtraMenu.FastPickup = true; Config.ExtraMenu.PickupRange = 2.2f;
    Config.ExtraMenu.Hit = true; Config.ExtraMenu.HitboxScale = 2.5f;
    Config.ExtraMenu.Blueprints = true;
    BlueprintTierFilter::SetMask(BlueprintTierFilter::Mythic | BlueprintTierFilter::Legendary);
    SlideRange = 12.f; speedHackMultiplier = 1.25f; jumpHeightMultiplier = 1.5f;
    const char* names[]{"movement", "weapons", "protection", "blueprints", "narrow"};
    for (int capture = 0; capture < 5; ++capture) {
        const ImVec2 viewport = capture == 4 ? ImVec2(640, 360) : ImVec2(1280, 720);
        const auto windowSize = compact_ui::WindowSize(viewport);
        memory_tab::selected = capture == 4 ? memory_tab::Category::Movement : static_cast<memory_tab::Category>(capture);
        for (int frame = 0; frame < 4; ++frame) {
            io.DisplaySize = viewport;
            ImGui_ImplOpenGL3_NewFrame(); ImGui::NewFrame(); custom::UpdateTouchScroll();
            main_runtime_theme::ApplyAccentFromHue(); main_runtime_theme::ApplyThemeState();
            c::ApplyMainWindowStyle(ImGui::GetStyle());
            ImGui::SetNextWindowPos((viewport - windowSize) * .5f);
            ImGui::SetNextWindowSize(windowSize);
            ImGui::Begin("Compact NPC preview", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
            int page = 5;
            const auto shell = compact_ui::Draw(page);
            ImGui::SetCursorScreenPos(shell.contentMin);
            ImGui::BeginChild("##RuntimeContentHost", shell.contentSize, false,
                ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
            memory_tab::Draw(ImGui::GetContentRegionAvail());
            ImGui::EndChild(); ImGui::End(); ImGui::Render();
            glViewport(0, 0, int(viewport.x), int(viewport.y));
            glClearColor(.075f, .08f, .095f, 1.f); glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            assert(glGetError() == GL_NO_ERROR);
        }
        const int width = int(viewport.x), height = int(viewport.y);
        std::vector<unsigned char> pixels(width * height * 4);
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        std::ofstream file(output / (std::string(names[capture]) + ".ppm"), std::ios::binary);
        file << "P6\n" << width << ' ' << height << "\n255\n";
        for (int y = height - 1; y >= 0; --y)
            for (int x = 0; x < width; ++x)
                file.write(reinterpret_cast<const char*>(pixels.data() + (y * width + x) * 4), 3);
        assert(file.good());
    }
    ImGui_ImplOpenGL3_Shutdown(); ImGui::DestroyContext();
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface); eglDestroyContext(display, context); eglTerminate(display);
}
