#pragma once

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <sstream>
#include <string>

#ifndef SHAIHUB_CHECK_REVISION
#define SHAIHUB_CHECK_REVISION "unversioned"
#endif

namespace graphics_check {
inline const char* GlString(GLenum name) {
    const auto* value = glGetString(name);
    return value ? reinterpret_cast<const char*>(value) : "unavailable";
}

inline const char* EglString(EGLDisplay display, EGLint name) {
    const char* value = eglQueryString(display, name);
    return value ? value : "unavailable";
}

inline std::string Run(int width, int height) {
    std::ostringstream report;
    report << "Source revision: " SHAIHUB_CHECK_REVISION "\n"
        << "ImGui: " << ImGui::GetVersion() << "\n"
        << "Surface: " << width << " x " << height << "\n";
    const EGLDisplay display = eglGetCurrentDisplay();
    if (display == EGL_NO_DISPLAY || eglGetCurrentContext() == EGL_NO_CONTEXT) {
        return report.str() + "Current GLES context: FAIL\n";
    }
    if (width < 32 || height < 32) return report.str() + "Drawable size: FAIL\n";
    report << "Current GLES context: PASS\n"
        << "EGL vendor: " << EglString(display, EGL_VENDOR) << "\n"
        << "EGL version: " << EglString(display, EGL_VERSION) << "\n"
        << "GL vendor: " << GlString(GL_VENDOR) << "\n"
        << "GL renderer: " << GlString(GL_RENDERER) << "\n"
        << "GL version: " << GlString(GL_VERSION) << "\n"
        << "GLSL version: " << GlString(GL_SHADING_LANGUAGE_VERSION) << "\n";
    // A one-shot check owns its context and releases all renderer resources on this GL thread.
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* context = ImGui::CreateContext();
    if (!context) return report.str() + "ImGui context: FAIL\n";
    ImGui::SetCurrentContext(context);
    auto& io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.DisplaySize = {static_cast<float>(width), static_cast<float>(height)};
    io.DeltaTime = 1.f / 60.f;
    io.Fonts->AddFontDefault();
    io.FontGlobalScale = height / 100.f;
    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.04f, 0.04f, 0.04f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    bool initialized = ImGui_ImplOpenGL3_Init("#version 300 es");
    report << "Production GLES backend initialization: " << (initialized ? "PASS" : "FAIL") << "\n";
    if (initialized) {
        bool resources = ImGui_ImplOpenGL3_CreateDeviceObjects();
        report << "Shader and font resources: " << (resources ? "PASS" : "FAIL") << "\n";
        if (resources) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui::NewFrame();
            auto* draw = ImGui::GetBackgroundDrawList();
            draw->AddRectFilled({width * .05f, height * .15f},
                {width * .95f, height * .85f}, IM_COL32(255, 153, 0, 255), height * .08f);
            draw->AddText({width * .1f, height * .36f}, IM_COL32(0, 0, 0, 255), "SHAIHUB GLES CHECK");
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            const GLenum renderError = glGetError();
            unsigned char pixel[4] = {};
            glReadPixels(width / 2, height / 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            const GLenum readError = glGetError();
            const bool passed = renderError == GL_NO_ERROR && readError == GL_NO_ERROR &&
                pixel[0] > 200 && pixel[1] > 90 && pixel[1] < 200 && pixel[2] < 60;
            report << "Orange panel pixel readback: " << (passed ? "PASS" : "FAIL") << "\n"
                << "Sample RGBA: " << int(pixel[0]) << "," << int(pixel[1]) << ","
                << int(pixel[2]) << "," << int(pixel[3]) << "\n"
                << "GL render/read errors: " << renderError << "/" << readError << "\n";
        }
        ImGui_ImplOpenGL3_Shutdown();
    }
    ImGui::DestroyContext(context);
    ImGui::SetCurrentContext(previous);
    report << "This checks GLES in the diagnostic app. Game startup and graphics API remain untested.\n";
    return report.str();
}
}
