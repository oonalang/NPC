#include "SpotifyWindow.h"
#if defined(__ANDROID__)
#include <jni.h>
#include <chrono>
#include <mutex>

extern JavaVM* VM;

namespace spotify_window {
namespace {
std::mutex bridgeMutex;
jclass windowClass = nullptr;
jmethodID showMethod = nullptr, closeMethod = nullptr, externalMethod = nullptr, statusMethod = nullptr;
std::string message = "Open the window to sign in to Spotify.";
std::chrono::steady_clock::time_point statusAfter{};

class Env {
public:
    JNIEnv* value = nullptr;
    Env() {
        if (!VM) return;
        const jint result = VM->GetEnv(reinterpret_cast<void**>(&value), JNI_VERSION_1_6);
        if (result == JNI_EDETACHED) {
            if (VM->AttachCurrentThread(&value, nullptr) != JNI_OK) { value = nullptr; return; }
            attached = true;
        } else if (result != JNI_OK) { value = nullptr; return; }
        if (value->PushLocalFrame(24) != JNI_OK) {
            if (value->ExceptionCheck()) value->ExceptionClear();
            value = nullptr;
        } else framed = true;
    }
    ~Env() {
        if (framed) value->PopLocalFrame(nullptr);
        if (attached) VM->DetachCurrentThread();
    }
private:
    bool attached = false, framed = false;
};

bool Failed(JNIEnv* env) {
    if (!env->ExceptionCheck()) return false;
    env->ExceptionClear();
    return true;
}

// Native rendering threads do not inherit the APK class loader. Resolve through
// the Application when FindClass cannot see our Java window.
bool Resolve(JNIEnv* env) {
    if (windowClass) return true;
    jclass local = env->FindClass("com/android/support/SpotifyWindow");
    if (Failed(env)) local = nullptr;
    if (!local) {
        jclass thread = env->FindClass("android/app/ActivityThread");
        if (Failed(env) || !thread) return false;
        jmethodID current = env->GetStaticMethodID(thread, "currentApplication", "()Landroid/app/Application;");
        if (Failed(env) || !current) return false;
        jobject application = env->CallStaticObjectMethod(thread, current);
        if (Failed(env) || !application) return false;
        jclass applicationClass = env->GetObjectClass(application);
        if (Failed(env) || !applicationClass) return false;
        jmethodID getLoader = env->GetMethodID(applicationClass, "getClassLoader", "()Ljava/lang/ClassLoader;");
        if (Failed(env) || !getLoader) return false;
        jobject loader = env->CallObjectMethod(application, getLoader);
        if (Failed(env) || !loader) return false;
        jclass loaderClass = env->GetObjectClass(loader);
        if (Failed(env) || !loaderClass) return false;
        jmethodID load = env->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
        if (Failed(env) || !load) return false;
        jstring name = env->NewStringUTF("com.android.support.SpotifyWindow");
        if (Failed(env) || !name) return false;
        local = static_cast<jclass>(env->CallObjectMethod(loader, load, name));
        if (Failed(env) || !local) return false;
    }
    jmethodID show = env->GetStaticMethodID(local, "show", "()V");
    if (Failed(env) || !show) return false;
    jmethodID close = env->GetStaticMethodID(local, "close", "()V");
    if (Failed(env) || !close) return false;
    jmethodID external = env->GetStaticMethodID(local, "openExternal", "()V");
    if (Failed(env) || !external) return false;
    jmethodID status = env->GetStaticMethodID(local, "status", "()Ljava/lang/String;");
    if (Failed(env) || !status) return false;
    jclass global = static_cast<jclass>(env->NewGlobalRef(local));
    if (Failed(env) || !global) return false;
    windowClass = global;
    showMethod = show; closeMethod = close; externalMethod = external; statusMethod = status;
    return true;
}

bool Call(bool external) {
    std::lock_guard<std::mutex> lock(bridgeMutex);
    Env scope;
    if (!scope.value || !Resolve(scope.value)) {
        message = "Spotify window missing. Rebuild the APK with the Java files and manifest entry.";
        return false;
    }
    scope.value->CallStaticVoidMethod(windowClass, external ? externalMethod : showMethod);
    if (Failed(scope.value)) {
        message = "Spotify window could not open. Try the Spotify app.";
        return false;
    }
    message = external ? "Opening Spotify..." : "Opening Spotify window...";
    statusAfter = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    return true;
}
}

bool Open() { return Call(false); }
bool OpenExternal() { return Call(true); }

void Close() {
    std::lock_guard<std::mutex> lock(bridgeMutex);
    if (!windowClass) return;
    Env scope;
    if (!scope.value) return;
    scope.value->CallStaticVoidMethod(windowClass, closeMethod);
    Failed(scope.value);
    statusAfter = {};
}

std::string Status() {
    std::lock_guard<std::mutex> lock(bridgeMutex);
    const auto now = std::chrono::steady_clock::now();
    if (!windowClass || now < statusAfter) return message;
    statusAfter = now + std::chrono::seconds(1);
    Env scope;
    if (!scope.value) return message;
    auto status = static_cast<jstring>(scope.value->CallStaticObjectMethod(windowClass, statusMethod));
    if (Failed(scope.value) || !status) return message;
    const char* utf = scope.value->GetStringUTFChars(status, nullptr);
    if (Failed(scope.value) || !utf) return message;
    message.assign(utf);
    scope.value->ReleaseStringUTFChars(status, utf);
    return message;
}
}
#endif
