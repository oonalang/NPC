#include "../src/main/jni/ImGui/imgui.h"
#include "../src/main/jni/ImGui/imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <cassert>
#include <cstdio>

int main() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    assert(eglGetCurrentContext() == EGL_NO_CONTEXT);
    assert(!ImGui_ImplOpenGL3_Init("#version 300 es"));
    assert(io.BackendRendererUserData == nullptr);
    assert(io.BackendRendererName == nullptr);

    const auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
        eglGetProcAddress("eglGetPlatformDisplayEXT"));
    assert(getDisplay);
    const EGLDisplay display = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
    EGLint major, minor;
    assert(eglInitialize(display, &major, &minor));
    assert(eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint attributes[]{EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR, EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint count;
    assert(eglChooseConfig(display, attributes, &config, 1, &count) && count == 1);
    const EGLint contextAttributes[]{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    const EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    const EGLint surfaceAttributes[]{EGL_WIDTH, 32, EGL_HEIGHT, 32, EGL_NONE};
    const EGLSurface surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
    assert(context != EGL_NO_CONTEXT && surface != EGL_NO_SURFACE);
    assert(eglMakeCurrent(display, surface, surface, context));

    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
    assert(io.BackendRendererUserData != nullptr && io.BackendRendererName != nullptr);
    assert(ImGui_ImplOpenGL3_CreateDeviceObjects());
    assert(io.Fonts->TexID != nullptr);
    assert(glGetError() == GL_NO_ERROR);
    ImGui_ImplOpenGL3_Shutdown();
    assert(io.BackendRendererUserData == nullptr && io.BackendRendererName == nullptr);

    // Shader failures must reach the caller instead of publishing a ready renderer.
    assert(ImGui_ImplOpenGL3_Init("#version 999 es"));
    assert(!ImGui_ImplOpenGL3_CreateDeviceObjects());
    assert(io.Fonts->TexID == nullptr);
    ImGui_ImplOpenGL3_Shutdown();
    assert(io.BackendRendererUserData == nullptr && io.BackendRendererName == nullptr);

    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
    assert(ImGui_ImplOpenGL3_CreateDeviceObjects());
    assert(io.Fonts->TexID != nullptr);
    ImGui_ImplOpenGL3_Shutdown();

    assert(eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT));
    assert(!ImGui_ImplOpenGL3_Init("#version 300 es"));
    assert(io.BackendRendererUserData == nullptr && io.BackendRendererName == nullptr);
    ImGui::DestroyContext();
    assert(eglDestroySurface(display, surface));
    assert(eglDestroyContext(display, context));
    assert(eglTerminate(display));
    std::puts("OpenGL backend rejected absent contexts and invalid shaders, and initialized valid GLES3 resources");
}
