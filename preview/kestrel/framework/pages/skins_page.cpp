
// ================================================================================
// Official Telegram Bot: t.me/imguisource_bot
// Official Channels:
// 1. ImGui Source -> t.me/ImGui_Source_FIXNEY
// 2. shit src 🧨 -> t.me/il2cpp_src
// ================================================================================

#include "pages/skins_page.h"
#include "helpers/draw.h"
#include "helpers/fonts.h"
#include "helpers/text_field.h"
#include "helpers/toast.h"
#include "helpers/weapon_art.h"
#include "helpers/widgets.h"
#include "theme/anim.h"
#include "theme/colors.h"
#include "theme/layout.h"

#include "imgui_internal.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace skins_page
{
    namespace
    {
        using namespace skin_catalog;

        enum class view { inventory, catalog, customize };

        // Where the user is in the flow. Only the items are settings (and go into configs), this is not.
        struct flow
        {
            view              current = view::inventory;
            int               weapon  = 0;     // weapon shown in the catalog
            int               editing = -1;    // item being changed, -1 = a new one
            item              draft;
            text_field::state search;
            text_field::state name_tag;
        } ui;

        const char* skin_name(int skin) { return skin < 0 ? "Default" : skins[skin].name; }
        ImU32       rarity(int skin)    { return skin < 0 ? colors::text_muted : colors::rgb(skins[skin].rarity); }

        const char* condition(float wear)
        {
            if (wear < 0.07f) return "Factory New";
            if (wear < 0.15f) return "Minimal Wear";
            if (wear < 0.38f) return "Field-Tested";
            if (wear < 0.45f) return "Well-Worn";
            return "Battle-Scarred";
        }

        bool contains_text(const char* haystack, const char* needle)
        {
            if (!*needle)
                return true;
            for (; *haystack; ++haystack)
            {
                int i = 0;
                while (needle[i] && tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i]))
                    ++i;
                if (!needle[i])
                    return true;
            }
            return false;
        }

        // `text` cut to `width` with an ellipsis, stepping by whole UTF-8 characters.
        const char* fit(ImFont* font, const char* text, float width)
        {
            if (draw::measure(font, text).x <= width)
                return text;
            static char out[96];
            const float ellipsis = draw::measure(font, "\xE2\x80\xA6").x;
            int length = 0;
            for (const char* p = text; *p;)
            {
                unsigned c = 0;
                const int bytes = ImTextCharFromUtf8(&c, p, nullptr);
                if (draw::measure(font, text, p + bytes).x + ellipsis > width || length + bytes + 4 >= (int)sizeof(out))
                    break;
                memcpy(out + length, p, bytes);
                length += bytes;
                p += bytes;
            }
            memcpy(out + length, "\xE2\x80\xA6", 4);
            return out;
        }

        bool mouse_in(const rect& r)
        {
            return ImGui::IsWindowHovered() && r.contains(ImGui::GetIO().MousePos);
        }

        void open_catalog(int weapon)
        {
            ui.weapon  = weapon;
            ui.current = view::catalog;
            text_field::clear(ui.search);
            text_field::unfocus();
        }

        void open_customize(int editing, const item& draft)
        {
            ui.editing = editing;
            ui.draft   = draft;
            ui.current = view::customize;
            text_field::clear(ui.name_tag);
            snprintf(ui.name_tag.text, sizeof(ui.name_tag.text), "%s", draft.name_tag);
            ui.name_tag.cursor = (int)strlen(ui.name_tag.text);
            text_field::unfocus();
        }

        // --- pieces shared by the views --------------------------------------------------------------

        // Wheel scrolling for content taller than `r`, eased; returns the current offset and draws a thin bar.
        float scroll_area(const char* id, const rect& r, float content_h)
        {
            float* target = ImGui::GetStateStorage()->GetFloatRef(widgets::key(id, "scroll-target"), 0.f);
            const float limit = ImMax(0.f, content_h - r.height());
            if (mouse_in(r))
                *target -= ImGui::GetIO().MouseWheel * 90.f;
            const auto& io = ImGui::GetIO();
            const ImVec2 movement = io.MousePos - io.MouseClickedPos[ImGuiMouseButton_Left];
            if (io.MouseDown[ImGuiMouseButton_Left] && r.contains(io.MouseClickedPos[ImGuiMouseButton_Left]) &&
                std::fabs(movement.y) > std::fabs(movement.x) && io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Left] > 64.f)
                *target -= io.MouseDelta.y;
            *target = ImClamp(*target, 0.f, limit);
            const float offset = anim::follow(widgets::key(id, "scroll"), *target, 16.f);
            if (limit > 0.f)
            {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const float thumb = ImMax(28.f, r.height() * r.height() / content_h);
                const float y     = r.min.y + (r.height() - thumb) * (offset / limit);
                dl->AddRectFilled(ImVec2(r.max.x + 5.f, y), ImVec2(r.max.x + 8.f, y + thumb), widgets::faded(colors::line_hot), 2.f);
            }
            return offset;
        }

        void chip(ImDrawList* dl, ImVec2 pos, const char* text, ImU32 fill, ImU32 ink)
        {
            const ImVec2 size(ImFloor(draw::measure(fonts::caption(), text).x + 14.f), 18.f);
            dl->AddRectFilled(pos, pos + size, widgets::faded(fill), 9.f);
            draw::text(dl, fonts::caption(), rect::from_size(pos, size), widgets::faded(ink), text, 0.5f);
        }

        // The raised plate a skin sits on: a glow of its rarity color rising from the bottom and a rarity bar.
        void draw_plate(ImDrawList* dl, const rect& r, ImU32 color, float hover, float strength = 1.f)
        {
            dl->AddRectFilled(r.min, r.max, widgets::faded(colors::mix(colors::raised, colors::raised_hot, hover)), 10.f);
            draw::gradient_rect(dl, r, widgets::faded(colors::with_alpha(color, 0.f)),
                                widgets::faded(colors::with_alpha(color, (0.15f + 0.08f * hover) * strength)), 10.f, draw::direction::vertical);
            const rect bar(ImVec2(r.min.x + 14.f, r.max.y - 3.f), ImVec2(r.max.x - 14.f, r.max.y - 1.f));
            dl->AddRectFilled(bar.min, bar.max, widgets::faded(colors::with_alpha(color, 0.85f)), 1.f);
        }

        // The skin render, or the plain weapon for the default finish; it grows a little under the cursor.
        void draw_art(ImDrawList* dl, const rect& r, int weapon, int skin, float hover, float inset = 10.f)
        {
            draw::image_contain(dl, weapon_art::skin(weapon, skin), r.inset(inset - 4.f * hover, inset * 0.8f - 3.f * hover),
                                widgets::faded(colors::rgb(0xFFFFFF)));
        }

        // Tiles in a scrolling grid; calls `tile(index, rect, clip)` for the visible ones, where `clip` is
        // the part of the tile inside the viewport (the only part that takes clicks).
        template <typename F>
        void grid(const char* id, const rect& area, int count, float tile_h, F&& tile)
        {
            constexpr int columns = 4;
            const rect  viewport = rect(area.min, ImVec2(area.max.x - 10.f, area.max.y));
            const float tile_w   = ImFloor((viewport.width() - layout::skin_gap * (columns - 1)) / columns);
            const int   rows     = (count + columns - 1) / columns;
            const float content  = rows * tile_h + ImMax(0, rows - 1) * layout::skin_gap;
            const float offset   = scroll_area(id, viewport, content);

            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect(viewport.min, viewport.max, true);
            for (int i = 0; i < count; ++i)
            {
                const ImVec2 pos = viewport.min + ImVec2((tile_w + layout::skin_gap) * (float)(i % columns),
                                                         (tile_h + layout::skin_gap) * (float)(i / columns) - offset);
                const rect r = rect::from_size(ImFloor(pos), ImVec2(tile_w, tile_h));
                if (r.max.y < viewport.min.y || r.min.y > viewport.max.y)
                    continue;
                const rect clip(ImMax(r.min, viewport.min), ImMin(r.max, viewport.max));
                ImGui::PushID(i);
                tile(i, r, clip);
                ImGui::PopID();
            }
            dl->PopClipRect();
        }

        // --- inventory -------------------------------------------------------------------------------

        void delete_item(state& s, int index)
        {
            char message[96];
            snprintf(message, sizeof(message), "%s | %s removed", weapons[s.items[index].weapon].name, skin_name(s.items[index].skin));
            for (int w = 0; w < weapon_count; ++w)
            {
                if (s.equipped[w] == index) s.equipped[w] = -1;
                else if (s.equipped[w] > index) --s.equipped[w];
            }
            for (int i = index; i + 1 < s.item_count; ++i)
                s.items[i] = s.items[i + 1];
            s.items[--s.item_count] = item{};
            toast::show(toast::kind::info, message);
        }

        void draw_inventory(const rect& area, state& s)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            char title[48];
            snprintf(title, sizeof(title), "Inventory  ·  %d / %d", s.item_count, max_items);
            rect body = widgets::begin_card("inventory", title, area);
            body.cut_bottom(layout::card_pad);

            if (s.item_count == 0)
            {
                rect empty = body.align_center(ImVec2(body.width(), 70.f));
                draw::text(dl, fonts::label(), empty.cut_top(24.f), widgets::faded(colors::text_muted), "Nothing here yet. Add a skin to start.", 0.5f);
                const float w = widgets::button_width("Add skin", true);
                if (widgets::button("empty-add", "Add skin", icons::icon::plus, empty.cut_top(layout::button_h + 12.f).align_center(ImVec2(w, layout::button_h)),
                                    widgets::button_style::primary))
                {
                    ui.editing = -1;
                    open_catalog(0);
                }
                widgets::end_card();
                return;
            }

            int remove = -1;
            grid("inventory-grid", body, s.item_count, layout::item_tile_h, [&](int i, const rect& r, const rect& clip)
            {
                const item& it = s.items[i];
                const rect  picture(r.min, ImVec2(r.max.x, r.max.y - 44.f));
                const bool  is_equipped = s.equipped[it.weapon] == i;
                const float hover = anim::follow(widgets::key("item", "hover"), mouse_in(clip) ? 1.f : 0.f, 16.f);

                draw_plate(dl, picture, rarity(it.skin), hover);
                draw_art(dl, picture, it.weapon, it.skin, hover);

                ImVec2 tag = picture.min + ImVec2(8.f, 8.f);
                if (is_equipped)
                {
                    chip(dl, tag, "Equipped", colors::accent(), colors::on_accent);
                    tag.x += draw::measure(fonts::caption(), "Equipped").x + 20.f;
                }
                if (it.stattrak)
                    chip(dl, tag, "StatTrak", colors::rgb(0x000000, 0.45f), colors::rgb(0xF59E0B));

                // The actions go in before the tile itself, so they get the click instead of the tile.
                bool acted = false;
                if (hover > 0.5f)
                {
                    const rect trash = rect::from_size(ImVec2(picture.max.x - 34.f, picture.min.y + 6.f), ImVec2(28.f, 28.f));
                    if (clip.contains(trash.min) && widgets::icon_button("delete", icons::icon::trash, trash, true))
                    {
                        remove = i;
                        acted  = true;
                    }
                    const rect equip = rect::from_size(ImVec2(picture.min.x + 8.f, picture.max.y - 34.f), ImVec2(64.f, 26.f));
                    if (!is_equipped && clip.contains(equip.max) && widgets::button("equip", "Equip", icons::icon::count, equip))
                    {
                        s.equipped[it.weapon] = i;
                        char message[96];
                        snprintf(message, sizeof(message), "%s | %s equipped", weapons[it.weapon].name, skin_name(it.skin));
                        toast::show(toast::kind::success, message);
                        acted = true;
                    }
                }
                if (widgets::pressable("item", clip) && !acted)
                    open_customize(i, it);

                const ImVec2 text = ImVec2(r.min.x + 2.f, picture.max.y + 8.f);
                draw::text(dl, fonts::label(), text, widgets::faded(colors::mix(colors::text_muted, colors::text, 0.7f + 0.3f * hover)),
                           fit(fonts::label(), skin_name(it.skin), r.width() - 4.f));
                char line[64];
                if (it.name_tag[0]) snprintf(line, sizeof(line), "%s  ·  \"%s\"", weapons[it.weapon].name, it.name_tag);
                else                snprintf(line, sizeof(line), "%s  ·  %s", weapons[it.weapon].name, condition(it.wear));
                draw::text(dl, fonts::caption(), text + ImVec2(0.f, 18.f), widgets::faded(colors::text_faint), fit(fonts::caption(), line, r.width() - 4.f));
            });
            if (remove >= 0)
                delete_item(s, remove);
            widgets::end_card();
        }

        // --- catalog ---------------------------------------------------------------------------------

        void draw_weapon_list(const rect& r)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            rect body = widgets::begin_card("weapons", "Weapons", r);

            float selected_y = 0.f;
            float hovers[weapon_count] = {};
            rect  rows[weapon_count];
            for (int i = 0; i < weapon_count; ++i)
            {
                rows[i] = body.cut_top(layout::weapon_row_h);
                ImGui::PushID(i);
                bool hovered = false;
                if (widgets::pressable("weapon", rows[i], &hovered) && ui.weapon != i)
                {
                    ui.weapon = i;
                    text_field::clear(ui.search);
                }
                hovers[i] = anim::follow(widgets::key("weapon", "hover"), hovered && i != ui.weapon ? 1.f : 0.f, 16.f);
                ImGui::PopID();
                if (i == ui.weapon)
                    selected_y = rows[i].min.y - r.min.y;
                if (hovers[i] > 0.01f)
                    dl->AddRectFilled(rows[i].min - ImVec2(8.f, 0.f), rows[i].max + ImVec2(8.f, 0.f),
                                      widgets::faded(colors::with_alpha(colors::raised, 0.5f * hovers[i])), layout::control_radius);
            }

            // The selection slides in the card's own space.
            const float y = anim::follow(widgets::key("weapons", "selected"), selected_y, 16.f);
            const rect  selected = rect::from_size(ImVec2(r.min.x + layout::card_pad - 8.f, r.min.y + y),
                                                   ImVec2(r.width() - layout::card_pad * 2.f + 16.f, layout::weapon_row_h));
            dl->AddRectFilled(selected.min, selected.max, widgets::faded(colors::raised), layout::control_radius);
            dl->AddRectFilled(ImVec2(selected.min.x, selected.min.y + 14.f), ImVec2(selected.min.x + 3.f, selected.max.y - 14.f),
                              widgets::faded(colors::accent()), 2.f);

            for (int i = 0; i < weapon_count; ++i)
            {
                rect row = rows[i].inset(10.f, 0.f);
                const texture& icon = weapon_art::silhouette(i);
                const rect thumb = row.cut_right(72.f, 10.f);
                const ImVec2 pos = ImFloor(ImVec2(thumb.max.x - (float)icon.width, thumb.center().y - icon.height * 0.5f));
                dl->AddImage(icon.id, pos, pos + ImVec2((float)icon.width, (float)icon.height), icon.uv0, icon.uv1,
                             widgets::faded(i == ui.weapon ? colors::text : colors::text_faint));

                const ImU32 name_color = i == ui.weapon ? colors::text : colors::mix(colors::text_muted, colors::text, 0.6f + 0.4f * hovers[i]);
                draw::text(dl, fonts::label(), ImVec2(row.min.x, row.center().y - 17.f), widgets::faded(name_color), weapons[i].name);
                char count[24];
                snprintf(count, sizeof(count), "%d skins", weapons[i].count);
                draw::text(dl, fonts::caption(), ImVec2(row.min.x, row.center().y + 3.f), widgets::faded(colors::text_faint), count);
            }
            widgets::end_card();
        }

        void draw_catalog(const rect& area)
        {
            rect content = area;
            draw_weapon_list(content.cut_left(layout::weapons_w, layout::column_gap));

            ImDrawList* dl = ImGui::GetWindowDrawList();
            const weapon& w = weapons[ui.weapon];
            rect body = widgets::begin_card("catalog", w.name, content);
            body.cut_bottom(layout::card_pad);

            // Search sits in the card's title row.
            const rect title_row(content.min, ImVec2(content.max.x - layout::card_pad, content.min.y + layout::card_title_h));
            text_field::render("search", ui.search, "Search skins", title_row.align_right(ImVec2(200.f, layout::field_h - 6.f)));

            // Default first, then every skin whose name matches the search.
            int shown[256];
            int count = 0;
            if (contains_text("Default", ui.search.text))
                shown[count++] = -1;
            for (int i = w.first; i < w.first + w.count && count < IM_ARRAYSIZE(shown); ++i)
                if (contains_text(skins[i].name, ui.search.text))
                    shown[count++] = i;

            if (count == 0)
                draw::text(dl, fonts::label(), body.align_center(ImVec2(body.width(), 30.f)), widgets::faded(colors::text_muted),
                           "No skin matches the search.", 0.5f);

            ImGui::PushID(ui.weapon);
            grid("catalog-grid", body, count, layout::catalog_tile_h, [&](int i, const rect& r, const rect& clip)
            {
                const int  skin = shown[i];
                const rect picture(r.min, ImVec2(r.max.x, r.max.y - 26.f));
                bool hovered = false;
                if (widgets::pressable("skin", clip, &hovered))
                {
                    item draft   = ui.editing >= 0 ? ui.draft : item{};
                    draft.weapon = ui.weapon;
                    draft.skin   = skin;
                    open_customize(ui.editing, draft);
                }
                const float hover = anim::follow(widgets::key("skin", "hover"), hovered ? 1.f : 0.f, 16.f);
                draw_plate(dl, picture, rarity(skin), hover);
                draw_art(dl, picture, ui.weapon, skin, hover);
                draw::text(dl, fonts::label(), rect(ImVec2(r.min.x + 2.f, picture.max.y), r.max),
                           widgets::faded(colors::mix(colors::text_muted, colors::text, hover)), fit(fonts::label(), skin_name(skin), r.width() - 4.f));
            });
            ImGui::PopID();
            widgets::end_card();
        }

        // --- customize -------------------------------------------------------------------------------

        void save_draft(state& s)
        {
            item& d = ui.draft;
            snprintf(d.name_tag, sizeof(d.name_tag), "%s", ui.name_tag.text);
            int index = ui.editing;
            if (index < 0)
            {
                if (s.item_count >= max_items)
                {
                    toast::show(toast::kind::info, "The inventory is full, remove an item first");
                    return;
                }
                index = s.item_count++;
            }
            s.items[index] = d;
            s.equipped[d.weapon] = index;   // a saved item is put on right away
            char message[96];
            snprintf(message, sizeof(message), "%s | %s saved and equipped", weapons[d.weapon].name, skin_name(d.skin));
            toast::show(toast::kind::success, message);
            ui.current = view::inventory;
            text_field::unfocus();
        }

        void draw_preview(const rect& r)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const item& d = ui.draft;
            rect body = widgets::begin_card("preview", "Preview", r);
            body.cut_bottom(layout::card_pad);
            rect info = body.cut_bottom(50.f);
            const rect picture = body;

            draw_plate(dl, picture, rarity(d.skin), 0.f, 1.4f);
            draw_art(dl, picture, d.weapon, d.skin, 0.f, 18.f);

            if (d.stattrak)
            {
                char kills[32];
                snprintf(kills, sizeof(kills), "StatTrak  %05d", (int)d.kills);
                chip(dl, picture.min + ImVec2(12.f, 12.f), kills, colors::rgb(0x000000, 0.45f), colors::rgb(0xF59E0B));
            }
            if (ui.name_tag.text[0])
            {
                char tag[32];
                snprintf(tag, sizeof(tag), "\"%s\"", ui.name_tag.text);
                draw::text(dl, fonts::label(), rect(ImVec2(picture.min.x, picture.min.y + 9.f), ImVec2(picture.max.x - 14.f, picture.min.y + 31.f)),
                           widgets::faded(colors::text), tag, 1.f);
            }

            info.cut_top(10.f);
            draw::text(dl, fonts::heading(), info.min, widgets::faded(colors::text), skin_name(d.skin));
            char line[64];
            snprintf(line, sizeof(line), "%s  ·  %s", weapons[d.weapon].name, condition(d.wear));
            draw::text(dl, fonts::caption(), info.min + ImVec2(0.f, 22.f), widgets::faded(colors::text_muted), line);
            const float w = widgets::button_width("Change skin", false);
            if (widgets::button("change", "Change skin", icons::icon::count, rect::from_size(ImVec2(info.max.x - w, info.min.y + 2.f), ImVec2(w, 32.f))))
                open_catalog(d.weapon);
            widgets::end_card();
        }

        void draw_customize(const rect& area, state& s)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            item& d = ui.draft;
            rect content = area;
            draw_preview(content.cut_left(ImFloor(content.width() * 0.52f), layout::column_gap));

            rect body = widgets::begin_card("item", "Item", content);
            const rect heading(content.min, ImVec2(content.max.x - layout::card_pad, content.min.y + layout::card_title_h));
            draw::text(dl, fonts::label(), heading, widgets::faded(colors::accent()), condition(d.wear), 1.f);
            widgets::slider_row("wear", "Wear", &d.wear, 0.f, 1.f, "%.3f", body.cut_top(layout::slider_row_h), 0.001f);
            widgets::slider_row("seed", "Pattern seed", &d.seed, 0.f, 1000.f, "%.0f", body.cut_top(layout::slider_row_h));
            widgets::toggle_row("stattrak", "StatTrak", &d.stattrak, body.cut_top(layout::row_h));

            // The kill count unfolds under the StatTrak switch.
            const float kills_t = anim::follow(widgets::key("stattrak", "kills"), d.stattrak ? 1.f : 0.f, 14.f);
            if (kills_t > 0.01f)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * kills_t);
                if (!d.stattrak)
                    ImGui::BeginDisabled();
                const rect row = body.cut_top(ImFloor(layout::slider_row_h * kills_t));
                dl->PushClipRect(row.min, row.max, true);
                widgets::slider_row("kills", "Kill count", &d.kills, 0.f, 9999.f, "%.0f", rect::from_size(row.min, ImVec2(row.width(), layout::slider_row_h)));
                dl->PopClipRect();
                if (!d.stattrak)
                    ImGui::EndDisabled();
                ImGui::PopStyleVar();
            }

            rect tag_row = body.cut_top(layout::row_h + 10.f);
            draw::text(dl, fonts::label(), tag_row.cut_left(96.f), widgets::faded(colors::mix(colors::text_muted, colors::text, 0.55f)), "Name tag");
            text_field::render("name-tag", ui.name_tag, "No name tag", tag_row.align_right(ImVec2(tag_row.width(), layout::field_h)));
            // The item keeps 19 bytes; cut before a character that would not fit whole (UTF-8).
            int keep = (int)strlen(ui.name_tag.text);
            if (keep >= (int)sizeof(d.name_tag))
            {
                keep = (int)sizeof(d.name_tag) - 1;
                while (keep > 0 && (ui.name_tag.text[keep] & 0xC0) == 0x80)
                    --keep;
                ui.name_tag.text[keep] = 0;
                ui.name_tag.cursor = ImMin(ui.name_tag.cursor, keep);
            }

            rect actions(ImVec2(body.min.x, content.max.y - layout::card_pad - layout::button_h), ImVec2(body.max.x, content.max.y - layout::card_pad));
            if (widgets::button("save", "Save", icons::icon::save, actions.cut_right(widgets::button_width("Save", true), 8.f), widgets::button_style::primary))
                save_draft(s);
            if (widgets::button("cancel", "Cancel", icons::icon::count, actions.cut_right(widgets::button_width("Cancel", false))))
            {
                ui.current = view::inventory;
                text_field::unfocus();
            }
            widgets::end_card();
        }

        // Inventory / AK-47 / Redline - the earlier steps can be clicked to go back.
        void draw_breadcrumb(ImVec2 pos)
        {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const char* parts[3] = { "Inventory", nullptr, nullptr };
            int count = 1;
            if (ui.current != view::inventory) parts[count++] = weapons[ui.current == view::customize ? ui.draft.weapon : ui.weapon].name;
            if (ui.current == view::customize) parts[count++] = skin_name(ui.draft.skin);

            for (int i = 0; i < count; ++i)
            {
                const bool   last = i == count - 1;
                const ImVec2 size = draw::measure(fonts::body(), parts[i]);
                bool hovered = false;
                ImGui::PushID(i);
                if (!last && widgets::pressable("crumb", rect::from_size(pos, size), &hovered))
                {
                    if (i == 0) ui.current = view::inventory;
                    else        open_catalog(ui.draft.weapon);
                    text_field::unfocus();
                }
                ImGui::PopID();
                const float hover = anim::follow(ImGui::GetID(parts[i]), hovered ? 1.f : 0.f, 16.f);
                draw::text(dl, fonts::body(), pos, widgets::faded(last ? colors::accent() : colors::mix(colors::text_muted, colors::text, hover)), parts[i]);
                pos.x += size.x;
                if (!last)
                {
                    draw::text(dl, fonts::body(), pos + ImVec2(8.f, 0.f), widgets::faded(colors::text_faint), "/");
                    pos.x += 22.f;
                }
            }
        }
    }

    void render(const rect& area, state& s)
    {
        ImGui::PushID("skins");
        rect page = area;
        rect header = page.cut_top(layout::header_h).inset(layout::content_pad, 0.f);
        widgets::page_header(header, "Skins", "");
        draw_breadcrumb(ImVec2(header.min.x, header.center().y + 9.f));

        if (ui.current == view::inventory)
        {
            const float w = widgets::button_width("Add skin", true);
            if (widgets::button("add", "Add skin", icons::icon::plus, header.align_right(ImVec2(w, layout::button_h)), widgets::button_style::primary))
            {
                ui.editing = -1;
                open_catalog(ui.weapon);
            }
        }

        rect content = widgets::begin_fade_in("view-fade", (int)ui.current, page.inset(layout::content_pad, 0.f));
        content.max.y -= layout::content_pad;
        ImGui::PushID((int)ui.current);
        switch (ui.current)
        {
        case view::inventory: draw_inventory(content, s); break;
        case view::catalog:   draw_catalog(content); break;
        case view::customize: draw_customize(content, s); break;
        }
        ImGui::PopID();
        widgets::end_fade_in();
        ImGui::PopID();
    }

}
