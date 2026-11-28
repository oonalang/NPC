
// ================================================================================
// +------------------------------------------------+
// | TG Bot: @imguisource_bot                       |
// | ImGui Source: @ImGui_Source_FIXNEY                        |
// | shit src 🧨: @il2cpp_src                        |
// +------------------------------------------------+
// ================================================================================

#include "helpers/esp_preview.h"
#include "core/model_renderer.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"

#include "imgui_internal.h"

#include <cmath>

namespace
{
    constexpr float health_value = 76.f;
    constexpr float default_yaw  = -0.62f;   // three-quarter view, the drawn pistol toward the camera
    constexpr float two_pi       = 6.2831853f;

    // Drag to turn the model; it keeps spinning a little and settles back to the default view.
    struct turntable
    {
        float yaw       = default_yaw;
        float velocity  = 0.f;
        float idle_from = 0.f;
    } table;

    void update_turntable(const rect& area)
    {
        bool hovered = false, held = false;
        widgets::pressable("turn", area, &hovered, &held);
        const float dt = ImGui::GetIO().DeltaTime;
        if (hovered || held)
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        if (held)
        {
            const float step = -ImGui::GetIO().MouseDelta.x * 0.012f;
            table.yaw += step;
            table.velocity = dt > 0.f ? ImLerp(table.velocity, step / dt, 0.35f) : 0.f;
            table.idle_from = anim::now();
            return;
        }

        table.yaw += table.velocity * dt;
        table.velocity *= std::exp(-5.f * dt);
        if (anim::now() - table.idle_from > 2.5f)
        {
            // Back to the default view by the shorter way around.
            float target = default_yaw;
            while (target - table.yaw > 3.1415926f) target -= two_pi;
            while (table.yaw - target > 3.1415926f) target += two_pi;
            table.yaw += (target - table.yaw) * (1.f - std::exp(-2.5f * dt));
        }
    }

    // A ground grid in the model's space, so it turns together with the model.
    void draw_ground(ImDrawList* dl, ImVec2 origin, float alpha)
    {
        const ImVec2 center = model_renderer::ground_center();
        const float  cx = center.x, cy = center.y;
        constexpr float extent = 96.f, step = 16.f;
        constexpr int   pieces = 12;
        for (float k = -extent; k <= extent + 0.1f; k += step)
            for (int axis = 0; axis < 2; ++axis)
                for (int i = 0; i < pieces; ++i)
                {
                    const float t0 = -extent + 2.f * extent * (float)i / pieces;
                    const float t1 = -extent + 2.f * extent * (float)(i + 1) / pieces;
                    const float a[3] = { cx + (axis ? k : t0), cy + (axis ? t0 : k), 0.f };
                    const float b[3] = { cx + (axis ? k : t1), cy + (axis ? t1 : k), 0.f };
                    // Lines fade out with the distance from the model.
                    const float mid  = (t0 + t1) * 0.5f;
                    const float fade = 1.f - ImMin(1.f, std::sqrt(mid * mid + k * k) / extent);
                    if (fade <= 0.f)
                        continue;
                    dl->AddLine(origin + model_renderer::project(a), origin + model_renderer::project(b),
                                colors::rgb(0xFFFFFF, 0.07f * fade * fade * alpha));
                }

        // A soft contact shadow under the feet.
        for (int ring = 0; ring < 4; ++ring)
        {
            ImVec2 points[32];
            const float radius = 26.f - ring * 6.f;
            for (int i = 0; i < 32; ++i)
            {
                const float angle = two_pi * (float)i / 32.f;
                const float p[3] = { cx + std::cos(angle) * radius, cy + std::sin(angle) * radius, 0.2f };
                points[i] = origin + model_renderer::project(p);
            }
            dl->AddConvexPolyFilled(points, 32, colors::rgb(0x000000, 0.13f * alpha));
        }
    }

    // Classic ESP lines: the color with a dark 1 px outline on both sides, so it reads on any background.
    void outlined_line(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 color, float alpha)
    {
        dl->AddLine(a, b, colors::rgb(0x000000, 0.65f * alpha), 3.f);
        dl->AddLine(a, b, colors::with_alpha(color, alpha), 1.f);
    }

    void draw_box(ImDrawList* dl, const rect& box, esp_preview::box_kind kind, ImU32 color, float alpha)
    {
        if (kind == esp_preview::box_kind::full)
        {
            dl->AddRect(box.min - ImVec2(1.f, 1.f), box.max + ImVec2(1.f, 1.f), colors::rgb(0x000000, 0.65f * alpha));
            dl->AddRect(box.min + ImVec2(1.f, 1.f), box.max - ImVec2(1.f, 1.f), colors::rgb(0x000000, 0.65f * alpha));
            dl->AddRect(box.min, box.max, colors::with_alpha(color, alpha));
            return;
        }
        const float l = ImFloor(ImMin(box.width(), box.height()) * 0.24f);
        const ImVec2 c[4]  = { box.min, ImVec2(box.max.x, box.min.y), box.max, ImVec2(box.min.x, box.max.y) };
        const ImVec2 dx[4] = { ImVec2(l, 0.f), ImVec2(-l, 0.f), ImVec2(-l, 0.f), ImVec2(l, 0.f) };
        const ImVec2 dy[4] = { ImVec2(0.f, l), ImVec2(0.f, l), ImVec2(0.f, -l), ImVec2(0.f, -l) };
        for (int i = 0; i < 4; ++i)
        {
            outlined_line(dl, c[i], c[i] + dx[i], color, alpha);
            outlined_line(dl, c[i], c[i] + dy[i], color, alpha);
        }
    }

    void draw_skeleton(ImDrawList* dl, ImVec2 origin, ImU32 color, float alpha)
    {
        for (int i = 0; i < model_renderer::joint_count(); ++i)
        {
            const model_renderer::joint& j = model_renderer::joint_at(i);
            if (j.parent < 0)
                continue;
            const ImVec2 a = origin + model_renderer::project(model_renderer::joint_at(j.parent).position);
            const ImVec2 b = origin + model_renderer::project(j.position);
            outlined_line(dl, a, b, color, alpha);
        }
        const int head = model_renderer::find_joint("head_0");
        if (head < 0)
            return;
        const float* h = model_renderer::joint_at(head).position;
        const float center[3] = { h[0], h[1], h[2] + 2.5f };
        const float top[3]    = { h[0], h[1], h[2] + 7.f };
        const ImVec2 c = origin + model_renderer::project(center);
        const float  r = ImMax(3.f, c.y - (origin + model_renderer::project(top)).y);
        dl->AddCircle(c, r + 1.f, colors::rgb(0x000000, 0.65f * alpha), 0, 3.f);
        dl->AddCircle(c, r, colors::with_alpha(color, alpha), 0, 1.f);
    }
}

namespace esp_preview
{
    void draw(const char* id, ImDrawList* dl, const rect& area, const style& s)
    {
        ImGui::PushID(id);
        update_turntable(area);
        auto fade = [](const char* key, bool on) { return anim::follow(ImGui::GetID(key), on ? 1.f : 0.f, 12.f); };
        const float box_t      = fade("box", s.box);
        const float corners_t  = fade("corners", s.box_shape == box_kind::corners);
        const float name_t     = fade("name", s.name);
        const float health_t   = fade("health", s.health);
        const float skeleton_t = fade("skeleton", s.skeleton);
        const float distance_t = fade("distance", s.distance);
        const float weapon_t   = fade("weapon", s.weapon);
        const float chams_t    = fade("chams", s.chams);
        const float health_fill = anim::follow(ImGui::GetID("health-fill"), s.health ? health_value : 0.f, 6.f);
        ImGui::PopID();

        const rect   view   = rect(ImFloor(area.min), ImFloor(area.max));
        const ImVec2 origin = view.min;
        const float  alpha  = ((widgets::faded(colors::text) >> IM_COL32_A_SHIFT) & 0xFF) / 255.f;

        model_renderer::look look;
        look.yaw         = table.yaw;
        look.background  = colors::surface;
        look.chams_color = s.chams_color;
        look.chams       = chams_t;
        const ImTextureID image = model_renderer::render(view.size(), look);
        if (!image)
        {
            // Without assets/models the overlays have nothing to be placed from.
            draw::text(dl, fonts::label(), view, colors::with_alpha(colors::text_muted, alpha), "Local UI preview", 0.5f);
            return;
        }

        dl->PushClipRect(view.min, view.max, true);
        draw_ground(dl, origin, alpha);
        dl->AddImage(image, view.min, view.max, ImVec2(0.f, 0.f), ImVec2(1.f, 1.f), colors::rgb(0xFFFFFF, alpha));

        if (skeleton_t > 0.01f)
            draw_skeleton(dl, origin, s.skeleton_color, skeleton_t * alpha);

        ImVec2 lo, hi;
        model_renderer::bounds(lo, hi);
        const rect box(ImFloor(origin + lo - ImVec2(4.f, 4.f)), ImFloor(origin + hi + ImVec2(4.f, 2.f)));
        if (box_t > 0.01f)
        {
            // Switching the shape crossfades between the two.
            if (corners_t < 0.99f) draw_box(dl, box, box_kind::full, s.box_color, box_t * (1.f - corners_t) * alpha);
            if (corners_t > 0.01f) draw_box(dl, box, box_kind::corners, s.box_color, box_t * corners_t * alpha);
        }

        if (health_t > 0.01f)
        {
            const rect bar(ImVec2(box.min.x - 7.f, box.min.y), ImVec2(box.min.x - 4.f, box.max.y));
            dl->AddRectFilled(bar.min - ImVec2(1.f, 1.f), bar.max + ImVec2(1.f, 1.f), colors::rgb(0x000000, 0.7f * health_t * alpha));
            const float top = ImFloor(ImLerp(bar.max.y, bar.min.y, health_fill / 100.f));
            const ImU32 hp  = colors::mix(colors::health_low, colors::health_high, health_fill / 100.f);
            dl->AddRectFilled(ImVec2(bar.min.x, top), bar.max, colors::with_alpha(hp, health_t * alpha));
        }

        if (name_t > 0.01f)
        {
            const rect label(ImVec2(box.min.x - 60.f, box.min.y - 22.f), ImVec2(box.max.x + 60.f, box.min.y - 6.f));
            draw::text(dl, fonts::label(), label, colors::with_alpha(colors::text, name_t * alpha), "Player", 0.5f);
        }

        float below = box.max.y + 6.f;
        if (distance_t > 0.01f)
        {
            draw::text(dl, fonts::value(), rect(ImVec2(box.min.x - 60.f, below), ImVec2(box.max.x + 60.f, below + 16.f)),
                       colors::with_alpha(colors::text_muted, distance_t * alpha), "24 m", 0.5f);
            below += 16.f * distance_t;
        }
        if (weapon_t > 0.01f)
            draw::text(dl, fonts::caption(), rect(ImVec2(box.min.x - 60.f, below), ImVec2(box.max.x + 60.f, below + 16.f)),
                       colors::with_alpha(colors::text_muted, weapon_t * alpha), "M4A1-S", 0.5f);

        const rect hint(ImVec2(view.min.x, view.max.y - 30.f), ImVec2(view.max.x - 14.f, view.max.y - 10.f));
        draw::text(dl, fonts::caption(), hint, colors::with_alpha(colors::text_faint, alpha), "Drag to rotate", 1.f);
        dl->PopClipRect();
    }
}
