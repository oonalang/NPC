#include "../tools/android-graphics-check/graphics_probe.h"
#include <EGL/eglext.h>
#include <cassert>
#include <cstdio>

int main() {
    assert(graphics_check::Run(320, 120).find("Current GLES context: FAIL") != std::string::npos);
    const auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
        eglGetProcAddress("eglGetPlatformDisplayEXT"));
    assert(getDisplay);
    const EGLDisplay display = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    EGLint major, minor;
    assert(eglInitialize(display, &major, &minor));
    assert(eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint configAttributes[]{EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR, EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint count;
    assert(eglChooseConfig(display, configAttributes, &config, 1, &count) && count == 1);
    const EGLint contextAttributes[]{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    const EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    const EGLint surfaceAttributes[]{EGL_WIDTH, 320, EGL_HEIGHT, 120, EGL_NONE};
    const EGLSurface surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
    assert(context != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE);
    assert(eglMakeCurrent(display, surface, surface, context));
    assert(graphics_check::Run(0, 0).find("Drawable size: FAIL") != std::string::npos);

    // Repeated checks must release their GL objects and preserve any caller's ImGui context.
    ImGuiContext* previous = ImGui::CreateContext();
    for (int index = 0; index < 3; ++index) {
        const std::string report = graphics_check::Run(320, 120);
        assert(report.find("Production GLES backend initialization: PASS") != std::string::npos);
        assert(report.find("Shader and font resources: PASS") != std::string::npos);
        assert(report.find("Orange panel pixel readback: PASS") != std::string::npos);
        assert(report.find("FAIL") == std::string::npos);
        assert(ImGui::GetCurrentContext() == previous);
        assert(ImGui::GetIO().BackendRendererUserData == nullptr);
        if (index == 0) std::puts(report.c_str());
    }
    ImGui::DestroyContext(previous);
    assert(eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT));
    assert(eglDestroySurface(display, surface));
    assert(eglDestroyContext(display, context));
    assert(eglTerminate(display));
    std::puts("Graphics check passed absent-context, invalid-size, repeated rendering and pixel verification tests");
}
