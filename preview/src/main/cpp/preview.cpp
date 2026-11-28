#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <algorithm>
#include <cfloat>
#include <chrono>
#include <string>

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "app/gui.h"
#include "helpers/fonts.h"
#include "helpers/text_field.h"

namespace {
JavaVM* vm = nullptr;
jobject view = nullptr;
jmethodID read_clipboard = nullptr;
jmethodID write_clipboard = nullptr;
std::string clipboard;
bool initialized = false;
bool pendingPointerReset = false;
int width = 1, height = 1;
float scale = 1.f;
std::chrono::steady_clock::time_point previous;

JNIEnv* environment() {
    JNIEnv* env = nullptr;
    return vm && vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK ? env : nullptr;
}

const char* readClipboard(ImGuiContext*) {
    auto* env = environment();
    if (!env || !view) return "";
    auto text = static_cast<jstring>(env->CallObjectMethod(view, read_clipboard));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return "";
    }
    clipboard.clear();
    if (text) {
        const char* bytes = env->GetStringUTFChars(text, nullptr);
        if (bytes) {
            clipboard = bytes;
            env->ReleaseStringUTFChars(text, bytes);
        }
        env->DeleteLocalRef(text);
    }
    return clipboard.c_str();
}

void writeClipboard(ImGuiContext*, const char* text) {
    auto* env = environment();
    if (!env || !view) return;
    auto value = env->NewStringUTF(text);
    if (!value) return;
    env->CallVoidMethod(view, write_clipboard, value);
    env->DeleteLocalRef(value);
    if (env->ExceptionCheck()) env->ExceptionClear();
}

void destroy(JNIEnv* env) {
    if (initialized) {
        gui::shutdown();
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
        initialized = false;
    }
    if (view) {
        env->DeleteGlobalRef(view);
        view = nullptr;
    }
    clipboard.clear();
    pendingPointerReset = false;
}

ImGuiKey keyFor(int key) {
    if (key >= 29 && key <= 54) return static_cast<ImGuiKey>(ImGuiKey_A + key - 29);
    if (key >= 7 && key <= 16) return static_cast<ImGuiKey>(ImGuiKey_0 + key - 7);
    if (key >= 131 && key <= 142) return static_cast<ImGuiKey>(ImGuiKey_F1 + key - 131);
    if (key >= 144 && key <= 153) return static_cast<ImGuiKey>(ImGuiKey_Keypad0 + key - 144);
    switch (key) {
        case 67: return ImGuiKey_Backspace;
        case 66: return ImGuiKey_Enter;
        case 21: return ImGuiKey_LeftArrow;
        case 22: return ImGuiKey_RightArrow;
        case 19: return ImGuiKey_UpArrow;
        case 20: return ImGuiKey_DownArrow;
        case 55: return ImGuiKey_Comma;
        case 56: return ImGuiKey_Period;
        case 57: return ImGuiKey_LeftAlt;
        case 58: return ImGuiKey_RightAlt;
        case 59: return ImGuiKey_LeftShift;
        case 60: return ImGuiKey_RightShift;
        case 61: return ImGuiKey_Tab;
        case 62: return ImGuiKey_Space;
        case 68: return ImGuiKey_GraveAccent;
        case 69: return ImGuiKey_Minus;
        case 70: return ImGuiKey_Equal;
        case 71: return ImGuiKey_LeftBracket;
        case 72: return ImGuiKey_RightBracket;
        case 73: return ImGuiKey_Backslash;
        case 74: return ImGuiKey_Semicolon;
        case 75: return ImGuiKey_Apostrophe;
        case 76: return ImGuiKey_Slash;
        case 82: return ImGuiKey_Menu;
        case 92: return ImGuiKey_PageUp;
        case 93: return ImGuiKey_PageDown;
        case 112: return ImGuiKey_Delete;
        case 111: return ImGuiKey_Escape;
        case 113: return ImGuiKey_LeftCtrl;
        case 114: return ImGuiKey_RightCtrl;
        case 115: return ImGuiKey_CapsLock;
        case 116: return ImGuiKey_ScrollLock;
        case 117: return ImGuiKey_LeftSuper;
        case 118: return ImGuiKey_RightSuper;
        case 120: return ImGuiKey_PrintScreen;
        case 121: return ImGuiKey_Pause;
        case 122: return ImGuiKey_Home;
        case 123: return ImGuiKey_End;
        case 124: return ImGuiKey_Insert;
        case 143: return ImGuiKey_NumLock;
        case 154: return ImGuiKey_KeypadDivide;
        case 155: return ImGuiKey_KeypadMultiply;
        case 156: return ImGuiKey_KeypadSubtract;
        case 157: return ImGuiKey_KeypadAdd;
        case 158: return ImGuiKey_KeypadDecimal;
        case 160: return ImGuiKey_KeypadEnter;
        case 161: return ImGuiKey_KeypadEqual;
        default: return ImGuiKey_None;
    }
}
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeCreate(JNIEnv* env, jclass, jobject object) {
    destroy(env);
    env->GetJavaVM(&vm);
    view = env->NewGlobalRef(object);
    auto cls = env->GetObjectClass(object);
    read_clipboard = env->GetMethodID(cls, "readClipboard", "()Ljava/lang/String;");
    write_clipboard = env->GetMethodID(cls, "writeClipboard", "(Ljava/lang/String;)V");
    env->DeleteLocalRef(cls);
    if (!view || !read_clipboard || !write_clipboard) {
        destroy(env);
        return JNI_FALSE;
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendPlatformName = "yhana_android";
    io.ConfigFlags |= ImGuiConfigFlags_IsTouchScreen;
    io.DisplaySize = {920, 600};
    auto& platform = ImGui::GetPlatformIO();
    platform.Platform_GetClipboardTextFn = readClipboard;
    platform.Platform_SetClipboardTextFn = writeClipboard;
    if (!ImGui_ImplOpenGL3_Init("#version 300 es")) {
        ImGui::DestroyContext();
        destroy(env);
        return JNI_FALSE;
    }
    gui::initialize();
    io.FontDefault = fonts::body();
    initialized = true;
    previous = std::chrono::steady_clock::now();
    __android_log_print(ANDROID_LOG_INFO, "YHANA", "Native KESTREL UI initialized on GLES3");
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeResize(JNIEnv*, jclass, jint w, jint h) {
    width = std::max(1, int(w));
    height = std::max(1, int(h));
    scale = std::max(.1f, std::min((width - 16.f) / 920.f, (height - 16.f) / 600.f));
    if (!initialized) return;
    gui::cancel_touch();
    pendingPointerReset = false;
    auto& io = ImGui::GetIO();
    io.AddMouseButtonEvent(0, false);
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    io.DisplaySize = {width / scale, height / scale};
    io.DisplayFramebufferScale = {scale, scale};
    io.MouseDragThreshold = 7.f / scale;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeFrame(JNIEnv*, jclass) {
    if (!initialized) return 0;
    auto& io = ImGui::GetIO();
    const auto now = std::chrono::steady_clock::now();
    io.DeltaTime = std::clamp(std::chrono::duration<float>(now - previous).count(), 1.f / 240.f, .1f);
    previous = now;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    gui::render();
    if (pendingPointerReset && ImGui::IsMouseReleased(0)) {
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        pendingPointerReset = false;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Enter)) text_field::unfocus();
    if (!gui::visible()) {
        ImGui::SetNextWindowPos({16, 16});
        ImGui::SetNextWindowSize({144, 52});
        ImGui::Begin("##restore_yhana", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
        if (ImGui::Button("Show YHANA", {-1, -1})) gui::toggle();
        ImGui::End();
    }
    ImGui::Render();
    glViewport(0, 0, width, height);
    glClearColor(.063f, .063f, .082f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return (gui::visible() ? 1 : 0) | (text_field::any_focused() ? 2 : 0);
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativePointer(JNIEnv*, jclass, jint action, jfloat x, jfloat y) {
    if (!initialized) return;
    auto& io = ImGui::GetIO();
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    if (action == 3) {
        pendingPointerReset = false;
        gui::cancel_touch();
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        io.AddMouseButtonEvent(0, false);
        return;
    }
    io.AddMousePosEvent(x / scale, y / scale);
    if (action == 0) {
        pendingPointerReset = false;
        io.AddMouseButtonEvent(0, true);
    }
    if (action == 1) {
        pendingPointerReset = true;
        io.AddMouseButtonEvent(0, false);
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeText(JNIEnv* env, jclass, jstring text) {
    if (!initialized || !text) return;
    const jchar* characters = env->GetStringChars(text, nullptr);
    if (!characters) return;
    auto& io = ImGui::GetIO();
    const auto length = env->GetStringLength(text);
    for (jsize index = 0; index < length; ++index) {
        if (characters[index] == '\n') {
            io.AddKeyEvent(ImGuiKey_Enter, true);
            io.AddKeyEvent(ImGuiKey_Enter, false);
        } else io.AddInputCharacterUTF16(characters[index]);
    }
    env->ReleaseStringChars(text, characters);
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeKey(JNIEnv*, jclass, jint key, jboolean down, jint modifiers) {
    if (!initialized) return;
    auto& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Shift, (modifiers & 1) != 0);
    io.AddKeyEvent(ImGuiMod_Alt, (modifiers & 2) != 0);
    io.AddKeyEvent(ImGuiMod_Ctrl, (modifiers & 4096) != 0);
    io.AddKeyEvent(ImGuiMod_Super, (modifiers & 65536) != 0);
    const auto mapped = keyFor(key);
    if (mapped != ImGuiKey_None) io.AddKeyEvent(mapped, down);
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeUnfocus(JNIEnv*, jclass) {
    if (initialized) text_field::unfocus();
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeToggle(JNIEnv*, jclass) {
    if (initialized) gui::toggle();
}

extern "C" JNIEXPORT void JNICALL
Java_com_yhana_preview_PreviewActivity_00024PreviewView_nativeDestroy(JNIEnv* env, jclass) {
    destroy(env);
}
