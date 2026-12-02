#include "../src/main/jni/Lite/ComicWidgets.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#ifdef COMIC_GPU_TEST
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include "../src/main/jni/ImGui/imgui_impl_opengl3.h"
#endif

namespace {
struct Fixture {
    ImRect radio, swatch, slider, toggle, combo, input;
    char text[64]{};
    int radioValue = 0, current = 0;
    float value = 1.f;
    bool enabled = false, disabled = false, demo = false;
    bool allowTagEdit = false, editingTag = false;
    float minimum = .5f, maximum = 1.5f;
    float sliderWidth = 400.f;
    const char* options[18] = {"SHAICOM (Lite)", "SHAICOM (Full)", "Reduced motion", "Option 4",
        "Option 5", "Option 6", "Option 7", "Option 8", "Option 9", "Option 10", "Option 11", "Option 12",
        "Option 13", "Option 14", "Option 15", "Option 16", "Option 17", "Option 18"};
    int count = 3;
    int radioChanges = 0, swatchChanges = 0, sliderChanges = 0, toggleChanges = 0, comboChanges = 0;
    int tagEditRequests = 0;
    float comboY = 400.f;
} state;

ImRect Last() { return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}; }
void Frame() {
    ImGui::NewFrame();
    const auto size = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({16, 16});
    ImGui::SetNextWindowSize({size.x - 32, size.y - 32});
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Comic::GetTheme().bg_panel);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {28, 28});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 6});
    ImGui::Begin("Comic widgets", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
    if (state.demo) Comic::DemoAppearance();
    else {
        ImGui::BeginDisabled(state.disabled);
        state.radioChanges += Comic::RadioPill("Dark", &state.radioValue, 1);
        state.radio = Last();
        state.swatchChanges += Comic::AccentSwatch(Comic::GetTheme().swatches[1],
            Comic::GetTheme().accent == Comic::GetTheme().swatches[1]);
        state.swatch = Last();
        ImGui::SetNextItemWidth(state.sliderWidth);
        bool editRequested = false;
        state.sliderChanges += Comic::FancySlider("UI scaling", &state.value, state.minimum, state.maximum, "%.2fx",
            state.allowTagEdit ? &editRequested : nullptr, state.editingTag ? "1.00" : nullptr, state.editingTag);
        state.tagEditRequests += editRequested;
        state.slider = Last();
        state.toggleChanges += Comic::ComicToggle("Enable VFX", &state.enabled);
        state.toggle = Last();
        Comic::InputText("##search",state.text,sizeof(state.text),{400,44});
        state.input=Last();
        ImGui::SetCursorScreenPos({60, state.comboY});
        ImGui::SetNextItemWidth(400);
        state.comboChanges += Comic::ComicCombo("Motion", &state.current, state.options, state.count);
        state.combo = Last();
        ImGui::EndDisabled();
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    ImGui::Render();
    assert(GImGui->StyleVarStack.Size == 0 && GImGui->ColorStack.Size == 0 && GImGui->DisabledStackSize == 0);
    const auto* data = ImGui::GetDrawData();
    assert(data->TotalVtxCount < 30000);
    for (const auto* list : data->CmdLists) {
        for (const auto& vertex : list->VtxBuffer)
            assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
        for (const auto& command : list->CmdBuffer) {
            assert(command.TextureId == ImGui::GetIO().Fonts->TexID);
            assert(command.IdxOffset + command.ElemCount <= static_cast<unsigned>(list->IdxBuffer.Size));
            for (unsigned i = command.IdxOffset; i < command.IdxOffset + command.ElemCount; ++i)
                assert(list->IdxBuffer[i] + command.VtxOffset < static_cast<unsigned>(list->VtxBuffer.Size));
        }
    }
}
void Advance(int frames = 12) { for (int i = 0; i < frames; ++i) Frame(); }
void Tap(ImVec2 point) {
    auto& io = ImGui::GetIO();
    io.AddMousePosEvent(point.x, point.y); Frame();
    io.AddMouseButtonEvent(0, true); Frame();
    io.AddMouseButtonEvent(0, false); Frame(); Advance(2);
}
ImGuiWindow* Popup() {
    for (auto* window : GImGui->Windows)
        if (window->Active && !window->Hidden && (window->Flags & ImGuiWindowFlags_Popup)) return window;
    return nullptr;
}
void Checks() {
    const auto& theme = Comic::GetTheme();
    for (bool hovered : {false, true}) {
        for (bool focused : {false, true}) {
            assert(Comic::SelectableFill(true, hovered, focused) == theme.accent);
            assert(Comic::SelectableFill(false, hovered, focused) != theme.accent);
        }
    }
    assert(Comic::SelectableFill(false, false, false) == theme.bg_control);
    assert(Comic::SelectableFill(false, false, true) != theme.bg_control);
    Advance();
    const ImGuiID poseId = ImHashStr("comic-pose-test");
    const ImRect original({10,10},{210,54});
    const auto rest = Comic::Detail::PressPose(original,poseId,false);
    assert(rest.GetWidth()==original.GetWidth() && rest.GetHeight()==original.GetHeight());
    Comic::Detail::PressPose(original,poseId,true);
    Advance(8);
    const auto held = Comic::Detail::PressPose(original,poseId,true);
    assert(held.GetHeight()<original.GetHeight());
    Comic::Detail::ImpactStart(poseId);
    assert(Comic::Detail::ImpactPhase(poseId)<1.f);
    Advance(30);
    assert(Comic::Detail::ImpactPhase(poseId)==1.f);
    Comic::GetTheme().animate=false;
    const auto reduced = Comic::Detail::PressPose(original,poseId,true);
    assert(reduced.GetWidth()==original.GetWidth() && reduced.GetHeight()==original.GetHeight());
    Comic::GetTheme().animate=true;
    Tap(state.radio.GetCenter()); assert(state.radioValue == 1 && state.radioChanges == 1);
    Tap(state.radio.GetCenter()); assert(state.radioChanges == 1);
    Tap(state.swatch.GetCenter());
    assert(Comic::GetTheme().accent == Comic::GetTheme().swatches[1] && state.swatchChanges == 1);
    Tap(state.swatch.GetCenter()); assert(state.swatchChanges == 1);
    ImGui::GetIO().AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    Tap(state.toggle.GetCenter()); assert(state.enabled && state.toggleChanges == 1);
    Tap(state.toggle.GetCenter()); assert(!state.enabled && state.toggleChanges == 2);
    auto& io = ImGui::GetIO();
    const ImVec2 sliderCenter(state.slider.Min.x + 160, state.slider.Min.y + 58);
    io.AddMousePosEvent(sliderCenter.x, sliderCenter.y); Frame();
    io.AddMouseButtonEvent(0, true); Frame();
    io.AddMousePosEvent(10000, sliderCenter.y); Frame(); assert(state.value == 1.5f);
    io.AddMousePosEvent(-10000, sliderCenter.y); Frame(); assert(state.value == .5f);
    io.AddMouseButtonEvent(0, false); Frame();
    assert(state.sliderChanges >= 2);
    state.allowTagEdit = true;
    for (float width : {400.f, 600.f}) {
        state.sliderWidth = width; state.value = 1.f; Frame();
        const float trackY = state.slider.GetHeight() > 70.f ? state.slider.Min.y + 58.f : state.slider.GetCenter().y;
        const int requestsBefore = state.tagEditRequests;
        Tap({state.slider.Max.x - 35.f, trackY});
        assert(state.tagEditRequests == requestsBefore + 1 && state.value == 1.f);
        state.editingTag = true;
        Tap({state.slider.Min.x + 5.f, trackY});
        assert(state.value == 1.f);
        state.editingTag = false;
    }
    state.allowTagEdit = false; state.sliderWidth = 400.f; Frame();
    Comic::GetTheme().animate=true;
    Tap(state.input.GetCenter());
    io.AddInputCharactersUTF8("shai");Frame();assert(std::strcmp(state.text,"shai")==0);
    Frame();const int effectVertices=ImGui::GetDrawData()->TotalVtxCount;
    Advance(24);assert(ImGui::GetDrawData()->TotalVtxCount<effectVertices);
    io.AddKeyEvent(ImGuiKey_Escape,true);Frame();io.AddKeyEvent(ImGuiKey_Escape,false);Frame();
    ImFormatString(state.text,sizeof(state.text),"virtual keyboard");Frame();
    const int externalVertices=ImGui::GetDrawData()->TotalVtxCount;
    Advance(24);assert(std::strcmp(state.text,"virtual keyboard")==0 && ImGui::GetDrawData()->TotalVtxCount<externalVertices);
    Tap(state.combo.GetCenter()); Advance(); assert(Popup());
    auto* popup = Popup();
    Tap({popup->Pos.x + 120, popup->Pos.y + 8 + 42 * 1.5f});
    assert(state.current == 1 && state.comboChanges == 1 && !Popup());
    Tap(state.combo.GetCenter()); Advance(); assert(Popup());
    io.AddKeyEvent(ImGuiKey_Escape, true); Frame();
    io.AddKeyEvent(ImGuiKey_Escape, false); Advance(); assert(!Popup());
    Tap(state.combo.GetCenter()); Advance(); assert(Popup());
    Tap({900, 630}); Advance(); assert(!Popup());
    state.count = 18; state.comboY = 580;
    Frame(); Tap(state.combo.GetCenter()); Advance();
    popup = Popup(); assert(popup && popup->Pos.y < state.combo.Min.y);
    assert(popup->ScrollMax.y > 0);
    ImGui::SetScrollY(popup, popup->ScrollMax.y); Advance();
    Tap({popup->Pos.x + 150, popup->Pos.y + popup->Size.y - 8 - 21});
    assert(state.current == 17 && state.comboChanges == 2 && !Popup());
    state.disabled = true; state.comboY = 400; Frame();
    const float before = state.value;
    Tap(state.radio.GetCenter()); Tap(state.toggle.GetCenter()); Tap(state.slider.GetCenter()); Tap(state.combo.GetCenter());
    assert(state.toggleChanges == 2 && state.radioChanges == 1 && state.value == before && !Popup());
    state.disabled = false; state.minimum = state.maximum = 1.f; Frame();
    Tap(state.slider.GetCenter()); assert(state.value == before);
    state.minimum = 2; state.maximum = -2; Frame(); Tap(state.slider.GetCenter()); assert(state.value == before);
    state.minimum = -std::numeric_limits<float>::max(); state.maximum = std::numeric_limits<float>::max();
    Frame(); Tap(state.slider.GetCenter()); assert(std::isfinite(state.value));
    state.minimum = .5f; state.maximum = 1.5f; state.value = std::numeric_limits<float>::quiet_NaN();
    Frame(); Tap(state.slider.GetCenter()); assert(std::isfinite(state.value));
    state.count = 0; Frame(); Tap(state.combo.GetCenter()); assert(!Popup());
    state.count = 3; state.current = -1; Frame(); Tap(state.combo.GetCenter()); Advance(); assert(Popup());
    popup = Popup(); Tap({popup->Pos.x + 120, popup->Pos.y + 29}); assert(state.current == 0);
    Comic::GetTheme().animate = false;
    state.demo = true;
    for (const ImVec2 size : {ImVec2(1280, 720), ImVec2(640, 360), ImVec2(360, 780)}) {
        io.DisplaySize = size; Advance(3);
    }
    io.DisplaySize = {1280, 720}; Comic::SetAccent(Comic::GetTheme().swatches[0]); Advance(3);
    std::puts("Comic widgets: selection, live accent, touch toggles, clamped drag, popup selection/scroll/dismissal, disabled controls, invalid ranges, finite geometry and font-only draw commands passed");
}
#ifdef COMIC_GPU_TEST
void Capture(const std::filesystem::path& path) {
    const auto size = ImGui::GetIO().DisplaySize;
    glViewport(0, 0, static_cast<int>(size.x), static_cast<int>(size.y));
    glClearColor(.08f, .07f, .09f, 1.f); glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    ImVector<unsigned char> pixels;
    pixels.resize(static_cast<int>(size.x * size.y * 4));
    glReadPixels(0, 0, static_cast<int>(size.x), static_cast<int>(size.y), GL_RGBA, GL_UNSIGNED_BYTE, pixels.Data);
    assert(glGetError() == GL_NO_ERROR);
    FILE* file = std::fopen(path.c_str(), "wb"); assert(file);
    std::fprintf(file, "P6\n%d %d\n255\n", static_cast<int>(size.x), static_cast<int>(size.y));
    for (int y = static_cast<int>(size.y) - 1; y >= 0; --y)
        for (int x = 0; x < static_cast<int>(size.x); ++x)
            assert(std::fwrite(pixels.Data + (y * static_cast<int>(size.x) + x) * 4, 1, 3, file) == 3);
    std::fclose(file);
}
#endif
}

int main(int argc, char** argv) {
    assert(argc >= 2);
#ifdef COMIC_GPU_TEST
    const auto platformDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    assert(platformDisplay);
    const EGLDisplay display = platformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    EGLint major, minor; assert(eglInitialize(display, &major, &minor)); assert(eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint attributes[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config; EGLint count; assert(eglChooseConfig(display, attributes, &config, 1, &count) && count);
    const EGLint contextAttributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    const auto context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    const EGLint surfaceAttributes[] = {EGL_WIDTH, 1280, EGL_HEIGHT, 1024, EGL_NONE};
    const auto surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
    assert(context != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE);
    assert(eglMakeCurrent(display, surface, surface, context));
    std::printf("Renderer: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
#endif
    ImGui::CreateContext();
    auto& io = ImGui::GetIO(); io.IniFilename = io.LogFilename = nullptr;
    io.DisplaySize = {1280, 720}; io.DeltaTime = 1.f / 60.f;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigInputTrickleEventQueue = false;
    const std::filesystem::path root = argv[1];
    auto* body = io.Fonts->AddFontFromFileTTF((root / "src/main/jni/Assets/lite-body.ttf").c_str(), 18);
    auto* bold = io.Fonts->AddFontFromFileTTF((root / "src/main/jni/Assets/lite-title.otf").c_str(), 20);
    assert(body && bold); io.FontDefault = body; io.Fonts->Build();
    Comic::GetTheme().body_font = body; Comic::GetTheme().bold_font = bold;
#ifdef COMIC_GPU_TEST
    assert(ImGui_ImplOpenGL3_Init("#version 300 es")); ImGui_ImplOpenGL3_NewFrame();
#else
    io.Fonts->SetTexID(reinterpret_cast<ImTextureID>(1));
#endif
    Checks();
#ifdef COMIC_GPU_TEST
    assert(argc == 3); std::filesystem::create_directories(argv[2]);
    const std::filesystem::path output = argv[2];
    Capture(output / "appearance.ppm");
    state.demo = false; state.value = 1; Frame();
    Tap(state.combo.GetCenter()); Advance(); Capture(output / "dropdown.ppm");
    Tap({900, 630}); Advance();
    io.DisplaySize = {640, 360}; state.demo = true; Advance(); Capture(output / "compact.ppm");
    ImGui_ImplOpenGL3_Shutdown();
#endif
    Comic::GetTheme() = Comic::Theme{};
    Comic::ResetAnimations(); ImGui::DestroyContext();
#ifdef COMIC_GPU_TEST
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, surface); eglDestroyContext(display, context); eglTerminate(display);
#endif
}
