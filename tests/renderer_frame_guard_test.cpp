#include <cassert>
#include <cstdio>

using EGLBoolean = unsigned int;
using EGLDisplay = void*;
using EGLSurface = void*;
using EGLContext = void*;
using EGLint = int;
constexpr EGLBoolean EGL_FALSE = 0;
constexpr EGLBoolean EGL_TRUE = 1;
constexpr EGLDisplay EGL_NO_DISPLAY = nullptr;
constexpr EGLSurface EGL_NO_SURFACE = nullptr;
constexpr EGLContext EGL_NO_CONTEXT = nullptr;
constexpr EGLint EGL_WIDTH = 0x3057;
constexpr EGLint EGL_HEIGHT = 0x3056;

namespace {
int displayToken, surfaceToken, contextToken, otherDisplayToken;
EGLDisplay currentDisplay;
EGLContext currentContext;
int width, height, g_GlWidth, g_GlHeight;
bool widthQuerySucceeds, heightQuerySucceeds;
int forwarded, rendered;

EGLBoolean Forward(EGLDisplay display, EGLSurface surface) {
    ++forwarded;
    assert(display == nullptr || display == &displayToken);
    assert(surface == nullptr || surface == &surfaceToken);
    return EGL_TRUE;
}
EGLBoolean (*old_eglSwapBuffers)(EGLDisplay, EGLSurface) = Forward;
EGLContext eglGetCurrentContext() { return currentContext; }
EGLDisplay eglGetCurrentDisplay() { return currentDisplay; }
EGLBoolean eglQuerySurface(EGLDisplay, EGLSurface, EGLint attribute, EGLint* result) {
    if (attribute == EGL_WIDTH) {
        if (!widthQuerySucceeds) return EGL_FALSE;
        *result = width;
        return EGL_TRUE;
    }
    assert(attribute == EGL_HEIGHT);
    if (!heightQuerySucceeds) return EGL_FALSE;
    *result = height;
    return EGL_TRUE;
}

#define LOGE(...) ((void)0)
#define LOGI(...) ((void)0)
#define LOGW(...) ((void)0)
#include "production-renderer-frame-guard.inc"

void Reset() {
    currentDisplay = &displayToken;
    currentContext = &contextToken;
    width = 1920;
    height = 1080;
    // A failed query must not reuse the preceding frame's positive dimensions.
    g_GlWidth = 640;
    g_GlHeight = 480;
    widthQuerySucceeds = heightQuerySucceeds = true;
    forwarded = rendered = 0;
    old_eglSwapBuffers = Forward;
}

void RequireForwardOnly(EGLDisplay display = &displayToken, EGLSurface surface = &surfaceToken) {
    assert(hook_eglSwapBuffers(display, surface) == EGL_TRUE);
    assert(forwarded == 1 && rendered == 0);
}
}

int main() {
    Reset();
    assert(hook_eglSwapBuffers(&displayToken, &surfaceToken) == EGL_TRUE);
    assert(forwarded == 1 && rendered == 1);
    assert(g_GlWidth == width && g_GlHeight == height);

    Reset(); old_eglSwapBuffers = nullptr;
    assert(hook_eglSwapBuffers(&displayToken, &surfaceToken) == EGL_FALSE);
    assert(forwarded == 0 && rendered == 0);

    Reset(); RequireForwardOnly(EGL_NO_DISPLAY);
    Reset(); RequireForwardOnly(&displayToken, EGL_NO_SURFACE);
    Reset(); currentContext = EGL_NO_CONTEXT; RequireForwardOnly();
    Reset(); currentDisplay = EGL_NO_DISPLAY; RequireForwardOnly();
    Reset(); currentDisplay = &otherDisplayToken; RequireForwardOnly();
    Reset(); widthQuerySucceeds = false; RequireForwardOnly();
    Reset(); heightQuerySucceeds = false; RequireForwardOnly();
    Reset(); width = 0; RequireForwardOnly();
    Reset(); height = 0; RequireForwardOnly();
    Reset(); width = -1; RequireForwardOnly();
    Reset(); height = -1; RequireForwardOnly();

    std::puts("Production renderer frame guards passed for valid, absent, mismatched and failed EGL state");
}
