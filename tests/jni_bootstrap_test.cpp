#include <jni.h>
#include <cassert>
#include <thread>

#include "production-jni-bootstrap.inc"

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    SetANativeActivityVM(vm);
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_NativeBootstrapTest_hasCachedClass(JNIEnv*, jclass) {
    return g_unityPlayerClass != nullptr;
}

extern "C" JNIEXPORT void JNICALL
Java_com_android_support_NativeBootstrapTest_cacheAgain(JNIEnv*, jclass) {
    SetANativeActivityVM(g_vm);
}

static jboolean ReadActivity(JNIEnv* env) {
    jobject activity = GetCurrentActivity(env);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return JNI_FALSE;
    }
    if (activity) env->DeleteLocalRef(activity);
    return activity != nullptr;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_NativeBootstrapTest_readOnWorker(JNIEnv*, jclass) {
    jboolean found = JNI_FALSE;
    std::thread worker([&] {
        JNIEnv* env = nullptr;
#ifdef JNI_ATTACH_USES_VOID
        const int attached = g_vm->AttachCurrentThread(reinterpret_cast<void**>(&env), nullptr);
#else
        const int attached = g_vm->AttachCurrentThread(&env, nullptr);
#endif
        assert(attached == JNI_OK && env);
        found = ReadActivity(env);
        assert(g_vm->DetachCurrentThread() == JNI_OK);
    });
    worker.join();
    return found;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_android_support_NativeBootstrapTest_readWithoutCache(JNIEnv* env, jclass) {
    if (g_unityPlayerClass) env->DeleteGlobalRef(g_unityPlayerClass);
    g_unityPlayerClass = nullptr;
    g_unityPlayerActivity = nullptr;
    return ReadActivity(env);
}
