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
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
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
        draw->AddRectFilled(min, max, packed(k_bg_base), 8.0f);
        draw->AddRect(min, max, packed(k_border), 8.0f);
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

    constexpr float nav_start = 24.0f;
    constexpr float dock_top = 780.0f;
    constexpr float nav_gap = 8.0f;
    constexpr auto module_count = IM_ARRAYSIZE(modules);
    constexpr float module_width = (k_menu_width - nav_start - 20.0f - nav_gap * (module_count - 1)) / module_count;
    draw->AddRectFilled({origin.x + nav_start - 8.0f, origin.y + dock_top - 6.0f},
                        {header_end.x - 12.0f, origin.y + dock_top + 45.0f}, packed(k_bg_base), 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
    for (int i = 0; i < module_count; ++i)
    {
        ImGui::SetCursorPos({nav_start + (module_width + nav_gap) * i, dock_top});
        const bool active = m_page == i;
        ImGui::PushStyleColor(ImGuiCol_Button, active ? k_bg_card : k_bg_panel);
        ImGui::PushStyleColor(ImGuiCol_Text, active ? k_text_main : k_text_muted);
        if (ImGui::Button(modules[i], {module_width, 36.0f}) && !active)
        {
            m_page = i;
            reset_content_animation();
        }
        ImGui::PopStyleColor(2);
        if (m_page == i)
        {
            const auto min = ImGui::GetItemRectMin();
            const auto max = ImGui::GetItemRectMax();
            draw->AddRect(min, max, packed(k_border_light), 7.0f);
            draw->AddRectFilled({min.x + 15.0f, max.y - 2.0f}, {max.x - 15.0f, max.y}, packed(k_accent), 1.0f);
        }
    }
    ImGui::PopStyleVar();
}

void menu_t::draw_theme_panel()
{
    using palette = config::general_profile::interface_palette;
    struct theme
    {
        const char* name;
        palette colors;
    };
    static constexpr theme themes[]{
        {"Orbital", {{10, 15, 34, 255}, {19, 28, 55, 255}, {25, 36, 65, 255}, {18, 25, 48, 255},
                     {255, 172, 105, 255}, {240, 244, 255, 255}, {162, 178, 213, 255}, {255, 153, 99, 105},
                     {255, 153, 99, 46}}},
        {"Prism", {}},
        {"Aurora", {{6, 25, 27, 255}, {11, 41, 40, 255}, {20, 58, 53, 255}, {12, 44, 43, 255},
                    {77, 244, 163, 255}, {229, 255, 242, 255}, {155, 207, 194, 255}, {72, 232, 212, 105},
                    {66, 222, 174, 48}}},
        {"Obsidiana", {{17, 17, 21, 255}, {27, 27, 33, 255}, {39, 39, 48, 255}, {29, 29, 36, 255},
                       {232, 235, 244, 255}, {245, 246, 250, 255}, {169, 174, 191, 255}, {168, 178, 205, 110},
                       {152, 162, 182, 45}}},
        {"Solar", {{33, 16, 18, 255}, {53, 26, 29, 255}, {74, 35, 33, 255}, {55, 26, 28, 255},
                   {255, 165, 82, 255}, {255, 243, 226, 255}, {224, 169, 147, 255}, {255, 146, 86, 112},
                   {255, 120, 68, 48}}},
        {"Glacial", {{12, 25, 47, 255}, {18, 37, 65, 255}, {27, 53, 85, 255}, {20, 40, 70, 255},
                     {89, 201, 255, 255}, {227, 244, 255, 255}, {157, 193, 222, 255}, {96, 188, 254, 112},
                     {81, 176, 255, 50}}}
    };

    ImGui::SetCursorPos({16.0f, 708.0f});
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
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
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

void menu_t::draw_content()
{
    ImGui::SetCursorPos({8.0f, 54.0f});
    ImGui::BeginChild("##content", {710.0f, 650.0f}, false, ImGuiWindowFlags_NoScrollbar);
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
