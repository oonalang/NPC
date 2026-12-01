#include <cassert>
#include <cstdint>
#include <cstdio>

using jclass = void*;
using jfieldID = void*;
constexpr int JNI_OK = 0, JNI_VERSION_1_6 = 0x10006;
static int javaLookups = 0;
static int staticFieldLookups = 0;
static int unityClass;
struct JNIEnv {
    jclass FindClass(const char*) { ++javaLookups; return &unityClass; }
    bool ExceptionCheck() { return false; }
    void ExceptionClear() {}
    jfieldID GetStaticFieldID(jclass, const char*, const char*) { ++staticFieldLookups; return nullptr; }
    void* NewGlobalRef(void* pointer) { return pointer; }
    void DeleteLocalRef(void*) {}
} environment;
struct JavaVM {
    int GetEnv(void** env, int) { *env = &environment; return JNI_OK; }
};
static JavaVM* g_vm = nullptr;
static jclass g_unityPlayerClass = nullptr;
#include "production-vm.inc"

using EGLBoolean = unsigned;
using EGLDisplay = uintptr_t;
using EGLSurface = uintptr_t;
constexpr EGLBoolean EGL_FALSE = 0, EGL_TRUE = 1;
constexpr uintptr_t EGL_NO_CONTEXT = 0;
constexpr int EGL_WIDTH = 1, EGL_HEIGHT = 2;
static uintptr_t currentContext = 1, currentDisplay = 1;
static int width = 1280, height = 720;
static bool surfaceValid = true;
static int originalCalls = 0, renderCalls = 0;
static int g_GlWidth = 0, g_GlHeight = 0;
uintptr_t eglGetCurrentContext() { return currentContext; }
uintptr_t eglGetCurrentDisplay() { return currentDisplay; }
bool eglQuerySurface(EGLDisplay, EGLSurface, int dimension, int* value) {
    *value = dimension == EGL_WIDTH ? width : height;
    return surfaceValid;
}
EGLBoolean originalSwap(EGLDisplay, EGLSurface) { ++originalCalls; return EGL_TRUE; }
static EGLBoolean (*old_eglSwapBuffers)(EGLDisplay, EGLSurface) = &originalSwap;
#include "production-swap-prefix.inc"

int main() {
    JavaVM vm;
    SetANativeActivityVM(&vm);
    assert(g_vm == &vm && javaLookups == 1 && g_unityPlayerClass == &unityClass && staticFieldLookups == 0);
    SetANativeActivityVM(&vm);
    assert(javaLookups == 1 && staticFieldLookups == 0);
    SetANativeActivityVM(nullptr);
    assert(g_vm == nullptr);
    currentContext = EGL_NO_CONTEXT;
    assert(hook_eglSwapBuffers(1, 1) == EGL_TRUE && originalCalls == 1 && renderCalls == 0);
    currentContext = 1;
    currentDisplay = 2;
    assert(hook_eglSwapBuffers(1, 1) == EGL_TRUE && originalCalls == 2 && renderCalls == 0);
    currentDisplay = 1;
    surfaceValid = false;
    assert(hook_eglSwapBuffers(1, 1) == EGL_TRUE && originalCalls == 3 && renderCalls == 0);
    surfaceValid = true;
    width = 0;
    assert(hook_eglSwapBuffers(1, 1) == EGL_TRUE && originalCalls == 4 && renderCalls == 0);
    width = 1280;
    assert(hook_eglSwapBuffers(1, 1) == EGL_TRUE && originalCalls == 4 && renderCalls == 1);
    old_eglSwapBuffers = nullptr;
    assert(hook_eglSwapBuffers(1, 1) == EGL_FALSE && originalCalls == 4 && renderCalls == 1);
    std::puts("Deferred Unity static field lookup and EGL startup guards passed");
}
