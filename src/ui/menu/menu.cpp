#include <stdafx.hpp>
#include <render/presentation.hpp>
#include <platform/windows/input.hpp>
#include <scripting/runtime.hpp>
#include <config/first_run.hpp>
#include <game/input/bindings.hpp>
#include <config/hotkeys.hpp>
#include <features/visuals/visuals.hpp>
#include <features/visuals/hitsound.hpp>
#include <features/chams/preview.hpp>
#include <features/chams/renderer.hpp>
#include <render/text/localization.hpp>
#include <ui/menu/menu.hpp>
#include <ui/overlay/input.hpp>
#include <imgui.h>
#include <imgui_internal.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <ui/menu/internal.hpp>
#include <ui/overlay/overlay.hpp>

namespace ui
{
using namespace ui::menu::detail;

namespace
{
using palette = config::general_profile::interface_palette;
struct theme
{
    const char* name;
    palette colors;
    menu_appearance appearance;
};
constexpr theme themes[]{
    {"Orbital", {{10, 15, 34, 255}, {19, 28, 55, 255}, {25, 36, 65, 255}, {18, 25, 48, 255},
                 {255, 172, 105, 255}, {240, 244, 255, 255}, {162, 178, 213, 255}, {255, 153, 99, 105},
                 {255, 153, 99, 46}}, {menu_dock::bottom, menu_switch::pill, 15.0f, 0.96f, 0.65f}},
    {"Prism", {}, {menu_dock::left, menu_switch::diamond, 3.0f, 0.86f, 1.0f}},
    {"Aurora", {{6, 25, 27, 255}, {11, 41, 40, 255}, {20, 58, 53, 255}, {12, 44, 43, 255},
                {77, 244, 163, 255}, {229, 255, 242, 255}, {155, 207, 194, 255}, {72, 232, 212, 105},
                {66, 222, 174, 48}}, {menu_dock::top, menu_switch::pill, 19.0f, 0.73f, 0.8f}},
    {"Obsidiana", {{17, 17, 21, 255}, {27, 27, 33, 255}, {39, 39, 48, 255}, {29, 29, 36, 255},
                   {232, 235, 244, 255}, {245, 246, 250, 255}, {169, 174, 191, 255}, {168, 178, 205, 110},
                   {152, 162, 182, 45}}, {menu_dock::left, menu_switch::square, 3.0f, 1.0f, 0.0f}},
    {"Solar", {{33, 16, 18, 255}, {53, 26, 29, 255}, {74, 35, 33, 255}, {55, 26, 28, 255},
               {255, 165, 82, 255}, {255, 243, 226, 255}, {224, 169, 147, 255}, {255, 146, 86, 112},
               {255, 120, 68, 48}}, {menu_dock::right, menu_switch::diamond, 2.0f, 0.98f, 0.72f}},
    {"Glacial", {{12, 25, 47, 255}, {18, 37, 65, 255}, {27, 53, 85, 255}, {20, 40, 70, 255},
                 {89, 201, 255, 255}, {227, 244, 255, 255}, {157, 193, 222, 255}, {96, 188, 254, 112},
                 {81, 176, 255, 50}}, {menu_dock::top, menu_switch::outline, 11.0f, 0.68f, 0.45f}},
    {"Nebulosa", {{12, 9, 32, 255}, {24, 16, 55, 255}, {36, 24, 75, 255}, {22, 13, 46, 255},
                   {207, 128, 255, 255}, {251, 243, 255, 255}, {190, 166, 220, 255}, {178, 122, 255, 110},
                   {228, 121, 255, 52}},
                  {menu_dock::bottom, menu_switch::pill, 17.0f, 0.73f, 0.92f, menu_backdrop::nebula}},
    {"Hipervelocidade", {{4, 16, 30, 255}, {8, 31, 51, 255}, {13, 46, 66, 255}, {8, 24, 38, 255},
                         {58, 241, 255, 255}, {231, 252, 255, 255}, {134, 192, 213, 255}, {59, 219, 246, 116},
                         {74, 221, 250, 50}},
                        {menu_dock::top, menu_switch::diamond, 4.0f, 0.78f, 0.92f, menu_backdrop::hyperdrive}},
    {"Singularidade", {{20, 9, 19, 255}, {39, 16, 32, 255}, {62, 24, 40, 255}, {31, 11, 26, 255},
                       {255, 132, 156, 255}, {255, 243, 246, 255}, {220, 165, 181, 255}, {251, 114, 146, 113},
                       {255, 109, 146, 51}},
                      {menu_dock::right, menu_switch::outline, 9.0f, 0.80f, 0.85f, menu_backdrop::singularity}},
    {"Holograma", {{3, 12, 33, 255}, {7, 25, 57, 255}, {10, 38, 77, 255}, {5, 20, 43, 255},
                    {54, 228, 255, 255}, {222, 248, 255, 255}, {141, 184, 217, 255}, {56, 151, 255, 142},
                    {56, 217, 255, 63}},
                   {menu_dock::bottom, menu_switch::diamond, 4.0f, 0.79f, 0.95f, menu_backdrop::hologram}}
};
void draw_orbital_ribbons(ImDrawList* draw, ImVec2 center, float width, float height)
{
    const auto time = static_cast<float>(ImGui::GetTime());
    for (int band = 0; band < 3; ++band)
    {
        const float phase = time * 0.48f + band * 1.9f;
        const float drift = height * 0.08f * std::sin(phase);
        const ImVec2 start{center.x - width, center.y + drift + height * 0.16f * (band - 1)};
        const ImVec2 end{center.x + width, center.y - drift};
        const ImVec2 c1{center.x - width * 0.26f, center.y - height * (0.42f + 0.1f * std::cos(phase))};
        const ImVec2 c2{center.x + width * 0.32f, center.y + height * (0.37f + 0.08f * std::sin(phase))};
        const auto glow = band == 1 ? IM_COL32(115, 104, 255, 13) : IM_COL32(62, 140, 255, 11);
        const auto edge = band == 1 ? IM_COL32(177, 116, 255, 45) : IM_COL32(68, 149, 255, 39);
        draw->AddBezierCubic(start, c1, c2, end, glow, 13.0f, 28);
        draw->AddBezierCubic(start, c1, c2, end, edge, 1.25f, 28);
    }
}
} // namespace

void menu::detail::draw_theme_backdrop(ImDrawList* draw, ImVec2 min, ImVec2 max)
{
    const auto kind = g_menu_appearance.backdrop;
    if (kind == menu_backdrop::classic)
        return;

    const float time = static_cast<float>(ImGui::GetTime());
    const float width = max.x - min.x;
    const float height = max.y - min.y;
    const ImVec2 center{min.x + width * 0.52f, min.y + height * 0.53f};
    auto faint = k_accent;
    faint.w = 0.10f;
    auto light = k_accent;
    light.w = 0.48f;
    draw->PushClipRect(min, max, true);

    switch (kind)
    {
        case menu_backdrop::nebula:
            draw_orbital_ribbons(draw, center, width * 0.63f, height * 0.64f);
            for (int i = 0; i < 18; ++i)
            {
                const float x = static_cast<float>((i * 37 + 13) % 101) / 101.0f;
                const float y = static_cast<float>((i * 61 + 19) % 103) / 103.0f;
                light.w = 0.20f + 0.22f * (0.5f + 0.5f * std::sin(time * 1.8f + i));
                draw->AddCircleFilled({min.x + x * width, min.y + y * height}, i % 3 == 0 ? 2.0f : 1.1f,
                                      packed(light), 10);
            }
            break;
        case menu_backdrop::hyperdrive:
            for (int i = 0; i < 21; ++i)
            {
                const float angle = i * 2.3999632f;
                const float p = std::fmod(time * (0.24f + (i % 3) * 0.055f) + i * 0.173f, 1.0f);
                const ImVec2 direction{std::cos(angle) * width * 0.7f, std::sin(angle) * height * 0.7f};
                const ImVec2 a{center.x + direction.x * p * p, center.y + direction.y * p * p};
                const ImVec2 b{a.x + direction.x * p * 0.15f, a.y + direction.y * p * 0.15f};
                light.w = 0.12f + p * 0.42f;
                draw->AddLine(a, b, packed(faint), 4.0f);
                draw->AddLine(a, b, packed(light), 1.25f);
            }
            break;
        case menu_backdrop::singularity:
            for (int i = 0; i < 4; ++i)
            {
                const float rotation = 0.28f * i + 0.12f * std::sin(time * 0.5f);
                const ImVec2 radius{width * (0.23f + i * 0.07f), height * (0.12f + i * 0.06f)};
                draw->AddEllipse(center, radius, packed(faint), rotation, 48, 2.0f);
                const auto angle = time * (0.5f + i * 0.1f) + i * 1.2f;
                const float x = radius.x * std::cos(angle);
                const float y = radius.y * std::sin(angle);
                const ImVec2 light_pos{center.x + x * std::cos(rotation) - y * std::sin(rotation),
                                       center.y + x * std::sin(rotation) + y * std::cos(rotation)};
                draw->AddCircleFilled(light_pos, 7.0f, packed(faint), 16);
                draw->AddCircleFilled(light_pos, 2.5f, packed(light), 12);
            }
            break;
        case menu_backdrop::hologram:
        {
            const float horizon = min.y + height * 0.59f;
            const float phase = std::fmod(time * 0.48f, 1.0f);
            const ImVec2 focus{center.x, horizon};
            draw->AddRectFilledMultiColor({min.x, horizon}, max, IM_COL32(22, 98, 212, 0),
                                          IM_COL32(22, 98, 212, 0), IM_COL32(22, 98, 212, 45),
                                          IM_COL32(22, 98, 212, 45));
            for (int i = -8; i <= 8; ++i)
            {
                const ImVec2 foot{center.x + i * width / 13.0f, max.y};
                draw->AddLine(focus, foot, packed(faint), 1.0f);
            }
            for (int i = 0; i < 8; ++i)
            {
                const float depth = (i + phase) / 8.0f;
                const float y = std::lerp(horizon, max.y, depth * depth);
                light.w = 0.08f + depth * 0.19f;
                draw->AddLine({min.x, y}, {max.x, y}, packed(light), 1.0f);
            }
            for (int i = 0; i < 3; ++i)
            {
                const float pulse = std::fmod(time * 0.35f + i / 3.0f, 1.0f);
                light.w = (1.0f - pulse) * 0.32f;
                const ImVec2 radius{width * (0.17f + pulse * 0.25f), height * (0.044f + pulse * 0.07f)};
                draw->AddEllipse({center.x, min.y + height * 0.76f}, radius, packed(light), 0.0f, 40, 1.5f);
            }
            break;
        }
        case menu_backdrop::classic:
            break;
    }
    draw->PopClipRect();
}

bool menu_t::initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    return true;
}

void menu_t::map_pointer_to_layout(float& x, float& y, const float display_width,
                                   const float display_height) const noexcept
{
    if (!is_open())
        return;
    const auto scale = current_menu_scale(display_width, display_height);
    if (std::abs(scale - 1.0f) < 0.0001f)
        return;
    const auto origin = menu_transform_origin(display_width, display_height);
    x = origin.x + (x - origin.x) / scale;
    y = origin.y + (y - origin.y) / scale;
}

void menu_t::map_pointer_to_screen(float& x, float& y, const float display_width,
                                   const float display_height) const noexcept
{
    if (!is_open())
        return;
    const auto scale = current_menu_scale(display_width, display_height);
    if (std::abs(scale - 1.0f) < 0.0001f)
        return;
    const auto origin = menu_transform_origin(display_width, display_height);
    x = origin.x + (x - origin.x) * scale;
    y = origin.y + (y - origin.y) * scale;
}

void menu_t::reset_content_animation()
{
    m_content_animation = 0.0f;
}

void menu_t::poll_hotkey()
{
    // A fresh installation shows the guide by itself, without the menu; it waits for the movement keys like a normal open.
    const bool guide_wanted = config::first_run::pending();
    if (!guide_wanted)
        m_guide_open_pending = false;
    else if (!m_guide_visible.load(std::memory_order_relaxed) && !m_open.load(std::memory_order_relaxed))
        m_guide_open_pending = true;

    const auto menu_key = config::lifecycle_keys().menu;
    const bool hotkey_is_down = (::GetAsyncKeyState(menu_key) & 0x8000) != 0;
    // While the guide is up it is modal: the menu key waits until the guide is finished.
    const bool guide_modal = guide_wanted && m_guide_visible.load(std::memory_order_relaxed);
    if (hotkey_is_down && !m_menu_hotkey_was_down && !guide_modal)
    {
        if (m_open.load(std::memory_order_relaxed))
        {
            m_open.store(false, std::memory_order_release);
            m_open_pending = false;
        }
        else
            m_open_pending = !m_open_pending;
    }
    m_menu_hotkey_was_down = hotkey_is_down;

    const bool open_menu = m_open_pending && !m_open.load(std::memory_order_relaxed);
    if (!open_menu && !m_guide_open_pending)
        return;

    std::vector<std::uint16_t> movement_keys{};
    constexpr std::array movement_actions{
        game::input_action::forward,
        game::input_action::back,
        game::input_action::left,
        game::input_action::right,
    };
    for (const auto action : movement_actions)
    {
        for (const auto& binding : game::input_bindings().candidates(action))
        {
            if (binding.device == game::input_device::keyboard && binding.virtual_key &&
                std::ranges::find(movement_keys, binding.virtual_key) == movement_keys.end())
            {
                movement_keys.push_back(binding.virtual_key);
            }
        }
    }
    if (std::ranges::any_of(movement_keys, [](const std::uint16_t key)
                            { return platform::windows::bound_input().physical_key_down(key); }))
    {
        return;
    }

    if (open_menu)
        m_open.store(true, std::memory_order_release);
    if (m_guide_open_pending)
    {
        m_guide_front_pending = true;
        m_guide_open_pending = false;
        m_guide_visible.store(true, std::memory_order_release);
    }
    std::vector<platform::windows::input_gateway::key_transition> releases{};
    releases.reserve(movement_keys.size());
    for (const auto key : movement_keys)
        releases.push_back({key, false});
    for (std::size_t offset = 0; offset < releases.size(); offset += 8)
        platform::windows::bound_input().keys(
            std::span{releases}.subspan(offset, std::min<std::size_t>(8, releases.size() - offset)));
    platform::windows::bound_input().clear_movement_gates();
    m_open_pending = false;
    g_toggle_animations.clear();
    reset_content_animation();
}

void menu_t::draw()
{
    // "Show the guide again" from the open menu: nothing to wait for.
    if (config::first_run::pending() && m_open.load(std::memory_order_acquire) &&
        !m_guide_visible.load(std::memory_order_acquire))
    {
        m_guide_front_pending = true;
        m_guide_visible.store(true, std::memory_order_release);
    }
    const bool menu_open = m_open.load(std::memory_order_acquire);
    const bool guide_visible = m_guide_visible.load(std::memory_order_acquire);
    if (!menu_open && !guide_visible)
    {
        return;
    }
    const auto& colors = config::general_settings.palette;
    const auto* selected_theme = std::ranges::find(themes, colors, &theme::colors);
    g_menu_appearance = (selected_theme == std::ranges::end(themes) ? themes[0] : *selected_theme).appearance;
    synchronize_menu_palette();

    const auto display = ImGui::GetIO().DisplaySize;
    const auto menu_scale = current_menu_scale(display.x, display.y);
    const auto transform_origin = menu_transform_origin(display.x, display.y);
    const menu_render_scope render_scope{display, transform_origin, menu_scale};
    if (menu_open)
    {
        const auto initial_position = initial_menu_layout_position(display.x, display.y);
        ImGui::SetNextWindowPos(initial_position, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({k_menu_width, k_menu_height}, ImGuiCond_Always);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, g_menu_appearance.radius);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 4.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 10.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, k_text_main);
        ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4{0, 0, 0, 0});
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, k_border_light);
        ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, k_text_muted);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, k_bg_panel);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, k_bg_card);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, k_bg_card);
        ImGui::PushStyleColor(ImGuiCol_Button, k_bg_panel);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, k_bg_card);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, k_accent);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, k_bg_popup);
        ImGui::PushStyleColor(ImGuiCol_CheckMark, k_accent);
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, k_accent);
        ImGui::Begin("##prismcs2_native_menu", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoSavedSettings);

        const auto min = ImGui::GetWindowPos();
        const auto max = ImVec2{min.x + k_menu_width, min.y + k_menu_height};
        g_menu_min = min;
        g_menu_max = max;
        auto* draw = ImGui::GetWindowDrawList();
        draw->PushClipRectFullScreen();
        soft_shadow(draw, min, max, 8.0f, {0.0f, 14.0f}, 34.0f, {0, 0, 0, 1}, 1.0f);
        draw->PopClipRect();
        draw->AddRectFilled(min, max, packed(k_bg_base), g_menu_appearance.radius);
        draw->AddRect(min, max, packed(k_border), g_menu_appearance.radius);
        if (g_menu_appearance.backdrop == menu_backdrop::hologram)
        {
            constexpr float length = 27.0f;
            const ImVec2 frame[]{{min.x + 2.0f, min.y + length}, {min.x + 2.0f, min.y + 10.0f},
                                 {min.x + 10.0f, min.y + 2.0f}, {min.x + length, min.y + 2.0f}};
            draw->AddPolyline(frame, IM_ARRAYSIZE(frame), packed(k_accent), ImDrawFlags_None, 2.0f);
            const ImVec2 opposite[]{{max.x - 2.0f, max.y - length}, {max.x - 2.0f, max.y - 10.0f},
                                    {max.x - 10.0f, max.y - 2.0f}, {max.x - length, max.y - 2.0f}};
            draw->AddPolyline(opposite, IM_ARRAYSIZE(opposite), packed(k_accent), ImDrawFlags_None, 2.0f);
        }
        if (g_menu_appearance.backdrop != menu_backdrop::classic)
            draw_theme_backdrop(draw, {min.x + 4.0f, min.y + 53.0f}, {max.x - 4.0f, max.y - 7.0f});
        else if (g_menu_appearance.dock == menu_dock::bottom)
        {
            draw->PushClipRect({min.x + 4.0f, min.y + 53.0f}, {max.x - 4.0f, max.y - 7.0f}, true);
            draw_orbital_ribbons(draw, {min.x + k_menu_width * 0.52f, min.y + k_menu_height * 0.34f},
                                 k_menu_width * 0.54f, k_menu_height * 0.56f);
            draw->PopClipRect();
        }
        draw->AddLine({min.x + 20.0f, min.y + 1.0f}, {max.x - 20.0f, min.y + 1.0f}, packed(k_border_light));

        push_menu_font(render::fonts().menu_regular_12);
        draw_navigation();
        draw_theme_panel();
        draw_content();
        if (m_page == 3)
            draw_visual_editor();
        ImGui::PopFont();

        ImGui::End();

        ImGui::PopStyleColor(13);
        ImGui::PopStyleVar(5);
    }

    if (guide_visible)
    {
        push_menu_font(render::fonts().menu_regular_12);
        draw_guide();
        ImGui::PopFont();
    }
    scale_menu_draw_lists(transform_origin, menu_scale);
}

void menu_t::draw_navigation()
{
    static constexpr const char* modules[]{"Aimbot", "Recoil", "Triggerbot", "Visuais", "Utilitarios"};
    const auto origin = ImGui::GetWindowPos();
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 header_end{origin.x + k_menu_width, origin.y + 52.0f};
    draw->AddRectFilled(origin, header_end, packed(k_bg_panel), 8.0f, ImDrawFlags_RoundCornersTop);
    draw->AddLine({origin.x, header_end.y}, header_end, packed(k_border));
    draw->AddQuadFilled({origin.x + 24.0f, origin.y + 7.0f}, {origin.x + 43.0f, origin.y + 26.0f},
                        {origin.x + 24.0f, origin.y + 45.0f}, {origin.x + 5.0f, origin.y + 26.0f}, packed(k_accent));
    draw->AddQuadFilled({origin.x + 24.0f, origin.y + 18.0f}, {origin.x + 32.0f, origin.y + 26.0f},
                        {origin.x + 24.0f, origin.y + 34.0f}, {origin.x + 16.0f, origin.y + 26.0f}, packed(k_bg_panel));
    ImGui::SetCursorPos({54.0f, 12.0f});
    push_menu_font(render::fonts().menu_brand_30);
    ImGui::TextUnformatted("PrismCS2");
    ImGui::PopFont();

    const auto dock = g_menu_appearance.dock;
    const bool vertical = dock == menu_dock::left || dock == menu_dock::right;
    const float nav_start = dock == menu_dock::left ? 16.0f : dock == menu_dock::right ? 1058.0f : 24.0f;
    const float dock_top = vertical ? 122.0f : dock == menu_dock::top ? 60.0f : 780.0f;
    constexpr float nav_gap = 8.0f;
    constexpr float button_height = 42.0f;
    constexpr auto module_count = IM_ARRAYSIZE(modules);
    const float module_width = vertical ? 94.0f :
        (k_menu_width - nav_start - 20.0f - nav_gap * (module_count - 1)) / module_count;
    const auto dock_right = vertical ? origin.x + nav_start + module_width + 6.0f : header_end.x - 12.0f;
    const auto dock_bottom = dock_top + (vertical ? module_count * (button_height + nav_gap) : 45.0f);
    draw->AddRectFilled({origin.x + nav_start - 6.0f, origin.y + dock_top - 6.0f},
                        {dock_right, origin.y + dock_bottom}, packed(k_bg_base), g_menu_appearance.radius);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, g_menu_appearance.radius);
    for (int i = 0; i < module_count; ++i)
    {
        ImGui::SetCursorPos({nav_start + (vertical ? 0.0f : (module_width + nav_gap) * i),
                             dock_top + (vertical ? (button_height + nav_gap) * i : 0.0f)});
        const bool active = m_page == i;
        ImGui::PushStyleColor(ImGuiCol_Button, active ? k_bg_card : k_bg_panel);
        ImGui::PushStyleColor(ImGuiCol_Text, active ? k_text_main : k_text_muted);
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {0.5f, 0.92f});
        if (ImGui::Button(modules[i], {module_width, button_height}) && !active)
        {
            m_page = i;
            reset_content_animation();
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        if (ImGui::IsItemHovered() && g_menu_appearance.glow > 0.0f)
            draw->AddRect(min, max, packed(k_accent), g_menu_appearance.radius, 0, 1.5f);
        const auto selection = animate_selection(ImGui::GetItemID(), m_page == i);
        const ImVec2 icon{(min.x + max.x) * 0.5f, min.y + 13.0f - selection * 2.0f};
        const auto tint = packed(mix(k_text_muted, k_accent, selection));
        if (selection > 0.01f && g_menu_appearance.glow > 0.0f)
        {
            const auto phase = static_cast<float>(ImGui::GetTime()) * 2.4f;
            auto halo = k_accent;
            halo.w *= selection * g_menu_appearance.glow * (0.35f + 0.14f * std::sin(phase));
            draw->AddCircle(icon, 11.0f + 1.5f * std::sin(phase), packed(halo), 32, 1.0f);
            draw->PathArcTo(icon, 14.0f, phase, phase + 1.8f, 12);
            draw->PathStroke(packed(halo), 0, 1.5f);
            soft_shadow(draw, min, max, g_menu_appearance.radius, {0.0f, 0.0f}, 9.0f, k_accent, halo.w * 0.55f);
        }
        switch (i)
        {
            case 0:
                draw->AddCircle(icon, 6.0f, tint, 24, 1.25f);
                draw->AddLine({icon.x - 8.0f, icon.y}, {icon.x + 8.0f, icon.y}, tint, 1.25f);
                draw->AddLine({icon.x, icon.y - 8.0f}, {icon.x, icon.y + 8.0f}, tint, 1.25f);
                break;
            case 1:
                draw->AddLine({icon.x - 7.0f, icon.y + 5.0f}, {icon.x + 6.0f, icon.y - 6.0f}, tint, 1.5f);
                draw->AddLine({icon.x + 6.0f, icon.y - 6.0f}, {icon.x - 1.0f, icon.y - 6.0f}, tint, 1.5f);
                draw->AddLine({icon.x + 6.0f, icon.y - 6.0f}, {icon.x + 6.0f, icon.y + 1.0f}, tint, 1.5f);
                break;
            case 2:
                draw->AddQuadFilled({icon.x + 3.0f, icon.y - 8.0f}, {icon.x - 6.0f, icon.y + 1.0f},
                                    {icon.x + 5.0f, icon.y - 1.0f}, {icon.x - 2.0f, icon.y + 8.0f}, tint);
                break;
            case 3:
                draw->AddEllipse(icon, {9.0f, 5.0f}, tint, 0.0f, 24, 1.25f);
                draw->AddCircleFilled(icon, 2.5f, tint);
                break;
            case 4:
                for (const auto cell : {ImVec2{-7.0f, -7.0f}, ImVec2{1.0f, -7.0f},
                                        ImVec2{-7.0f, 1.0f}, ImVec2{1.0f, 1.0f}})
                    draw->AddRect({icon.x + cell.x, icon.y + cell.y},
                                  {icon.x + cell.x + 5.0f, icon.y + cell.y + 5.0f}, tint);
                break;
        }
        if (m_page == i)
        {
            draw->AddRect(min, max, packed(k_border_light), g_menu_appearance.radius);
            draw->AddRectFilled({min.x + 15.0f, max.y - 2.0f}, {max.x - 15.0f, max.y}, packed(k_accent), 1.0f);
        }
    }
    ImGui::PopStyleVar();
}

void menu_t::draw_theme_panel()
{
    ImGui::SetCursorPos({16.0f, g_menu_appearance.dock == menu_dock::top ? 766.0f : 708.0f});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, k_bg_panel);
    ImGui::PushStyleColor(ImGuiCol_Border, k_border);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {14.0f, 8.0f});
    if (ImGui::BeginChild("##theme_panel", {k_menu_width - 32.0f, 62.0f},
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding))
    {
        push_menu_font(render::fonts().menu_semibold_13);
        ImGui::TextUnformatted("Temas");
        ImGui::PopFont();
        ImGui::SameLine(0.0f, 22.0f);
        const auto chip_width = (ImGui::GetContentRegionAvail().x - 8.0f * (IM_ARRAYSIZE(themes) - 1)) / IM_ARRAYSIZE(themes);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, g_menu_appearance.radius);
        for (const auto& item : themes)
        {
            const auto tint = menu_color(item.colors.accent);
            const bool selected = config::general_settings.palette == item.colors;
            ImGui::PushID(item.name);
            ImGui::PushStyleColor(ImGuiCol_Button, selected ? k_bg_card : k_bg_base);
            ImGui::PushStyleColor(ImGuiCol_Text, selected ? tint : k_text_main);
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {0.08f, 0.24f});
            if (ImGui::Button(item.name, {chip_width, 44.0f}))
                config::general_settings.palette = item.colors;
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
            const auto min = ImGui::GetItemRectMin();
            const auto max = ImGui::GetItemRectMax();
            auto* draw = ImGui::GetWindowDrawList();
            draw->AddRect(min, max, packed(selected ? tint : k_border), 7.0f);
            const ImVec4 swatches[]{menu_color(item.colors.background), menu_color(item.colors.card), tint,
                                    menu_color(item.colors.text)};
            for (int i = 0; i < IM_ARRAYSIZE(swatches); ++i)
            {
                const float x = min.x + 12.0f + (max.x - min.x - 24.0f) * i / IM_ARRAYSIZE(swatches);
                const float width = (max.x - min.x - 24.0f) / IM_ARRAYSIZE(swatches);
                draw->AddRectFilled({x, max.y - 14.0f}, {x + width - 3.0f, max.y - 7.0f}, packed(swatches[i]), 2.0f);
            }
            ImGui::PopID();
            if (&item != &themes[IM_ARRAYSIZE(themes) - 1])
                ImGui::SameLine(0.0f, 8.0f);
        }
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
}

void menu_t::draw_orbital_appearance()
{
    ImGui::SetCursorPos({16.0f + menu_body_x(), menu_body_y()});
    ImGui::BeginChild("##orbital_appearance", {328.0f, 650.0f}, ImGuiChildFlags_None,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground);
    const auto origin = ImGui::GetWindowPos();
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 center{origin.x + 164.0f, origin.y + 292.0f};
    draw->AddRectFilled(origin, {origin.x + 328.0f, origin.y + 650.0f}, packed(k_bg_panel), g_menu_appearance.radius);
    draw->AddRect(origin, {origin.x + 328.0f, origin.y + 650.0f}, packed(k_border), g_menu_appearance.radius);
    draw->AddCircleFilled(center, 122.0f, packed(mix(k_bg_panel, k_bg_card, 0.7f)), 64);
    draw->AddCircle(center, 140.0f, packed(k_border), 64);
    draw->AddCircle(center, 120.0f, packed(k_border_light), 64, 1.5f);
    draw->AddCircle(center, 86.0f, packed(k_border), 64);
    if (g_menu_appearance.backdrop != menu_backdrop::classic)
        draw_theme_backdrop(draw, {origin.x + 6.0f, origin.y + 8.0f}, {origin.x + 322.0f, origin.y + 642.0f});
    else if (g_menu_appearance.glow > 0.0f)
        draw_orbital_ribbons(draw, center, 154.0f, 250.0f);

    const float float_y = g_menu_appearance.glow * 6.0f * std::sin(static_cast<float>(ImGui::GetTime()) * 1.6f);
    const ImVec2 gem{center.x, center.y + float_y};
    if (g_menu_appearance.backdrop == menu_backdrop::hologram)
    {
        const ImVec2 pedestal{center.x, center.y + 88.0f};
        draw->AddEllipseFilled(pedestal, {78.0f, 20.0f}, IM_COL32(5, 24, 54, 220), 0.0f, 40);
        draw->AddEllipse(pedestal, {78.0f, 20.0f}, packed(k_accent), 0.0f, 40, 1.5f);
        draw->AddEllipse({pedestal.x, pedestal.y + 8.0f}, {88.0f, 25.0f}, packed(k_border_light), 0.0f, 40, 1.0f);
        draw->AddRectFilledMultiColor({gem.x - 36.0f, gem.y + 8.0f}, {gem.x + 36.0f, pedestal.y},
                                      IM_COL32(57, 208, 255, 0), IM_COL32(57, 208, 255, 0),
                                      IM_COL32(57, 208, 255, 48), IM_COL32(57, 208, 255, 48));
    }
    const ImVec2 top{gem.x, gem.y - 71.0f};
    const ImVec2 bottom{gem.x, gem.y + 71.0f};
    const ImVec2 left{gem.x - 63.0f, gem.y + 2.0f};
    const ImVec2 right{gem.x + 63.0f, gem.y + 2.0f};
    draw->AddTriangleFilled(top, left, gem, IM_COL32(142, 95, 245, 255));
    draw->AddTriangleFilled(top, gem, right, IM_COL32(97, 186, 254, 255));
    draw->AddTriangleFilled(left, bottom, gem, IM_COL32(83, 54, 176, 255));
    draw->AddTriangleFilled(gem, bottom, right, IM_COL32(80, 130, 221, 255));
    draw->AddLine(top, bottom, IM_COL32(213, 223, 255, 225), 1.0f);
    draw->AddLine(left, right, IM_COL32(213, 223, 255, 155), 1.0f);
    draw->AddLine(top, left, IM_COL32(231, 211, 255, 220), 1.0f);
    draw->AddLine(top, right, IM_COL32(231, 211, 255, 220), 1.0f);

    constexpr auto count = IM_ARRAYSIZE(themes);
    for (int i = 0; i < count; ++i)
    {
        const auto& item = themes[i];
        const auto angle = (-0.5f + 2.0f * i / count) * std::numbers::pi_v<float>;
        const ImVec2 node{center.x + 120.0f * std::cos(angle), center.y + 120.0f * std::sin(angle)};
        ImGui::PushID(item.name);
        ImGui::SetCursorScreenPos({node.x - 21.0f, node.y - 21.0f});
        if (ImGui::InvisibleButton("##orbital_theme", {42.0f, 42.0f}))
            config::general_settings.palette = item.colors;
        const auto tint = packed(menu_color(item.colors.accent));
        const bool active = config::general_settings.palette == item.colors;
        const bool hovered = ImGui::IsItemHovered();
        draw->AddCircleFilled(node, 20.0f, packed(hovered ? k_bg_card : k_bg_base), 32);
        draw->AddCircle(node, 20.0f, active || hovered ? tint : packed(k_border_light), 32, active ? 2.0f : 1.0f);
        draw->AddCircleFilled(node, active ? 7.0f : 5.0f, tint, 20);
        const auto width = ImGui::CalcTextSize(item.name).x;
        draw->AddText({node.x - width * 0.5f, node.y + 25.0f}, packed(k_text_main), item.name);
        if (hovered)
            ImGui::SetTooltip("%s", item.name);
        ImGui::PopID();
    }
    constexpr auto heading = "Aparência";
    draw->AddText({center.x - ImGui::CalcTextSize(heading).x * 0.5f, center.y + 174.0f},
                  packed(k_text_main), heading);
    ImGui::EndChild();
}

void menu_t::draw_visual_quick_controls()
{
    ImGui::SetCursorPos({356.0f + menu_body_x(), menu_body_y()});
    ImGui::PushStyleColor(ImGuiCol_ChildBg, k_bg_panel);
    ImGui::PushStyleColor(ImGuiCol_Border, k_border);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, g_menu_appearance.radius);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16.0f, 16.0f});
    if (ImGui::BeginChild("##visual_quick_controls", {290.0f, 650.0f},
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding))
    {
        push_menu_font(render::fonts().menu_semibold_13);
        ImGui::TextUnformatted("Visuais");
        ImGui::PopFont();
        ImGui::TextDisabled("Configure os elementos da prévia.");
        ImGui::Spacing();
        auto& player = config::visual_settings.m_player;
        struct quick_control { const char* label; const char* description; bool& enabled; };
        const quick_control controls[]{
            {"Caixa", "Contorno do jogador", player.m_box.enabled},
            {"Esqueleto", "Linhas das articulações", player.m_skeleton.enabled},
            {"Vida", "Barra com o estado de vida", player.m_health_bar.enabled},
            {"Nome", "Identificação do jogador", player.m_name.enabled},
            {"Chams", "Cor do modelo", config::visual_settings.m_chams.enabled},
            {"Colete", "Barra do nível de proteção", player.m_armor_bar.enabled},
        };
        for (const auto& control : controls)
        {
            ImGui::PushID(control.label);
            if (ImGui::InvisibleButton("##quick_switch", {ImGui::GetContentRegionAvail().x, 60.0f}))
                control.enabled = !control.enabled;
            const auto min = ImGui::GetItemRectMin();
            const auto max = ImGui::GetItemRectMax();
            auto* draw = ImGui::GetWindowDrawList();
            const bool hovered = ImGui::IsItemHovered();
            draw->AddRectFilled(min, max, packed(hovered ? k_bg_card : k_bg_base), g_menu_appearance.radius);
            draw->AddRect(min, max, packed(hovered && g_menu_appearance.glow > 0.0f ? k_accent : k_border),
                          g_menu_appearance.radius);
            draw->AddText({min.x + 14.0f, min.y + 11.0f}, packed(k_text_main), control.label);
            draw->AddText({min.x + 14.0f, min.y + 33.0f}, packed(k_text_muted), control.description);
            const ImVec2 track_min{max.x - 60.0f, min.y + 19.0f};
            const ImVec2 track_max{max.x - 15.0f, min.y + 41.0f};
            draw_theme_switch(draw, track_min, track_max, control.enabled ? 1.0f : 0.0f, hovered ? 1.0f : 0.0f);
            ImGui::PopID();
            ImGui::Spacing();
        }
        ImGui::Spacing();
        if (ImGui::Button("Ajustes avançados", {ImGui::GetContentRegionAvail().x, 34.0f}))
            m_visual_advanced = true;
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void menu_t::draw_content()
{
    if (m_page == 3 && !m_visual_advanced)
    {
        draw_orbital_appearance();
        draw_visual_quick_controls();
        return;
    }

    const bool advanced = m_page == 3;
    if (advanced)
    {
        ImGui::SetCursorPos({24.0f + menu_body_x(), menu_body_y() + 2.0f});
        if (ImGui::Button("Voltar à Visão Orbital"))
            m_visual_advanced = false;
    }
    ImGui::SetCursorPos({8.0f + menu_body_x(), menu_body_y() + (advanced ? 28.0f : 0.0f)});
    ImGui::BeginChild("##content", {710.0f, advanced ? 622.0f : 650.0f}, false,
                      advanced ? ImGuiWindowFlags_None : ImGuiWindowFlags_NoScrollbar);
    m_content_animation = std::min(1.0f, m_content_animation + ImGui::GetIO().DeltaTime / 0.14f);

    switch (m_page)
    {
        case 0: draw_aimbot(); break;
        case 1: draw_recoil(); break;
        case 2: draw_triggerbot(); break;
        case 3: draw_visuals(); break;
        case 4: draw_misc(); break;
    }
    ImGui::EndChild();
}
} // namespace ui
