#pragma once

#include "../ImGui/imgui.h"

#if defined(__ANDROID__)
#include <jni.h>
#endif

namespace lite_video {

struct Frame {
    ImTextureID texture = nullptr;
    float aspect = 1.f;
};

#if defined(__ANDROID__)
Frame PanelFrame(JavaVM* vm);
void EndFrame();
#endif

}
