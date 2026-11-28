
// ================================================================================
// Проверенные сурсы в боте @imguisource_bot
// Официальный канал: t.me/ImGui_Source_FIXNEY (ImGui Source)
// Второй канал: t.me/il2cpp_src (shit src 🧨)
// ================================================================================

#pragma once
#include "imgui.h"


// Draws the player model (assets/models/*.mdl) into an offscreen texture with depth and 4x MSAA, playing its
// idle animation (skinned on the GPU). Textures in assets/models/textures are used when they are there.
// The ESP preview puts that texture into the menu and draws its overlays from project().
namespace model_renderer
{
    struct joint
    {
        char   name[24];
        float  position[3];   // model space, Z up, inches - follows the animation
        int    parent;        // -1 = none
    };

    struct look
    {
        float  yaw        = 0.f;   // radians, 0 = the model faces the camera
        ImU32  background = 0;     // the color behind the texture, so the anti-aliased edges blend into it
        ImU32  chams_color = 0;
        float  chams      = 0.f;   // 0 = shaded model, 1 = flat chams color
    };

    bool initialize();
    void shutdown();

    // Renders a frame of `size` pixels and returns its texture. Call during the ImGui frame.
    ImTextureID render(ImVec2 size, const look& l);

    // Model-space point -> pixel inside the last rendered texture.
    ImVec2 project(const float position[3]);

    // Model-space x/y the camera turns around, on the floor under the model.
    ImVec2 ground_center();

    // Screen-space bounds of the whole model in the last rendered texture.
    void bounds(ImVec2& min, ImVec2& max);

    int          joint_count();
    const joint& joint_at(int index);
    int          find_joint(const char* name);
}
