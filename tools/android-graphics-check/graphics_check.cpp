#include <jni.h>
#include "graphics_probe.h"

extern "C" JNIEXPORT jstring JNICALL
Java_app_shaihub_graphicscheck_GraphicsCheckActivity_runGraphicsCheck(
    JNIEnv* env, jclass, jint width, jint height) {
    const std::string report = graphics_check::Run(width, height);
    return env->NewStringUTF(report.c_str());
}
