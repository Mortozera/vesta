#pragma once

#include <config/combat.hpp>
#include <config/visuals.hpp>
#include <config/misc.hpp>
#include <config/storage.hpp>
#include <memory>

namespace config
{

inline combat_profile combat_settings{};
inline visual_profile visual_settings{};
inline general_profile general_settings{};
inline configuration_store storage{};

struct runtime_snapshot
{
    combat_profile combat{};
    visual_profile visual{};
    general_profile general{};
};

inline std::shared_ptr<const runtime_snapshot> g_runtime_snapshot{
    std::make_shared<const runtime_snapshot>(runtime_snapshot{combat_settings, visual_settings, general_settings})};

inline void disable_locked_features(combat_profile& combat, visual_profile& visual, general_profile& general)
{
    combat.global.aimbot_rcs.enabled = false;
    for (auto& group : combat.overrides)
        group.aimbot_rcs.enabled = false;
    combat.global.triggerbot_enabled = false;
    combat.global.grenade_aim.enabled = false;
    visual.m_player.enabled = false;
    visual.m_chams.enabled = false;
    visual.m_radar.enabled = false;
    visual.m_item.enabled = false;
    visual.m_projectile.enabled = false;
    visual.m_bomb.enabled = false;
    visual.m_no_flash.enabled = false;
    visual.m_no_smoke.enabled = false;
    visual.m_crosshair.enabled = false;
    visual.m_sound.enabled = false;
    general.m_bullet_tracers.enabled = false;
    general.m_hitmarker.enabled = false;
    general.m_hitsound.enabled = false;
    general.m_hitsound.show_damage = false;
    general.auto_accept = false;
    general.obs_bypass = false;
    general.m_grenades.enabled = false;
    general.m_nade_helper.enabled = false;
    general.m_watermark.enabled = false;
    general.m_spectator_list.enabled = false;
    general.m_event_log.enabled = false;
    general.m_keybind_list.enabled = false;
    general.m_bunny_hop.enabled = false;
    general.m_edge_jump.enabled = false;
    general.m_walk_bot.enabled = false;
    general.m_auto_stop.enabled = false;
}

inline void publish_runtime_snapshot()
{
    disable_locked_features(combat_settings, visual_settings, general_settings);
    const auto next =
        std::make_shared<const runtime_snapshot>(runtime_snapshot{combat_settings, visual_settings, general_settings});
    std::atomic_store_explicit(&g_runtime_snapshot, next, std::memory_order_release);
}

[[nodiscard]] inline std::shared_ptr<const runtime_snapshot> get_runtime_snapshot()
{
    return std::atomic_load_explicit(&g_runtime_snapshot, std::memory_order_acquire);
}

nlohmann::json build_config_json();
// Decodes the known sections of a settings object into `into`; throws on a value of the wrong type. Sections and
// fields the document does not mention keep the values `into` already has.
void decode_config_json(const nlohmann::json& document, runtime_snapshot& into);
// Decodes into a copy and commits only a fully decoded document.
void apply_config_json(const nlohmann::json& document);
bool apply_default_config();

} // namespace config
