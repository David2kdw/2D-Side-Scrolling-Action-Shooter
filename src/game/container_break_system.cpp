#include "game/container_break_system.hpp"
#include <limits>
#include <cmath>

void ContainerBreakSystem::init()
{
    pending_break = false;
    pending_player = Entity{};
    pending_container = Entity{};
}

void ContainerBreakSystem::clear()
{
    pending_break = false;
    pending_player = Entity{};
    pending_container = Entity{};

    if (marker_alive &&
        (registry.motions.has(marker) ||
         registry.renderRequests.has(marker) ||
         registry.uiTags.has(marker)))
    {
        registry.remove_all_components_of(marker);
    }

    marker = Entity{};
    marker_alive = false;
}

bool ContainerBreakSystem::point_in_aabb(vec2 p, vec2 center, vec2 size) 
{
    vec2 half = size * 0.5f;
    return (p.x >= center.x - half.x && p.x <= center.x + half.x &&
            p.y >= center.y - half.y && p.y <= center.y + half.y);
}

void ContainerBreakSystem::ensure_marker() 
{
    if (marker_alive && registry.motions.has(marker) && registry.renderRequests.has(marker))
        return;

    marker = Entity();
    marker_alive = true;

    Motion& m = registry.motions.emplace(marker);
    m.position = {0.f, 0.f};
    m.velocity = {0.f, 0.f};
    m.scale = cfg.dot_scale_px;
    m.angle = 0.f;

    RenderRequest& rr = registry.renderRequests.emplace(marker);
    rr.used_effect = EFFECT_ASSET_ID::TEXTURED;
    rr.used_geometry = GEOMETRY_BUFFER_ID::SPRITE;
    rr.used_texture = TEXTURE_ASSET_ID::CROSSHAIR_GREEN;

    registry.uiTags.emplace(marker);
}

void ContainerBreakSystem::hide_marker() 
{
    if (!marker_alive) return;
    if (registry.motions.has(marker)) {
        registry.motions.get(marker).scale = {0.f, 0.f};
    }
}

bool ContainerBreakSystem::is_click_on_marker(Entity player, float cam_x, float cam_y) const
{
    if (!marker_alive) return false;
    if (!registry.inputs.has(player)) return false;
    if (!registry.motions.has(marker)) return false;

    const Input& input = registry.inputs.get(player);
    if (!input.left_clicked) return false;

    vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;
    const Motion& mm = registry.motions.get(marker);

    return point_in_aabb(mouse_world, mm.position, cfg.click_aabb_px);
}

bool ContainerBreakSystem::step(float elapsed_ms, Entity player, float cam_x, float cam_y)
{
    (void)elapsed_ms;

    if (pending_break)
    {
        if (!registry.playerExecutions.has(pending_player))
        {
            pending_break = false;
            pending_player = Entity{};
            pending_container = Entity{};
            hide_marker();
            return false;
        }

        PlayerExecution& pe = registry.playerExecutions.get(pending_player);

        if (!pe.active)
        {
            if (registry.destructibles.has(pending_container) && registry.health.has(pending_container))
            {
                destructible_apply_damage(pending_container, cfg.instant_break_damage, audio_system);
            }

            pending_break = false;
            pending_player = Entity{};
            pending_container = Entity{};
            hide_marker();
            return true;
        }

        hide_marker();
        return false;
    }

    if (!registry.inputs.has(player) || !registry.motions.has(player)) {
        hide_marker();
        return false;
    }

    Input& input = registry.inputs.get(player);
    Motion& pm = registry.motions.get(player);

    Entity best_container = Entity{};
    float best_d2 = std::numeric_limits<float>::infinity();

    for (Entity d : registry.destructibles.entities)
    {
        if (!registry.destructibles.has(d) || !registry.motions.has(d) || !registry.health.has(d))
            continue;

        const Motion& dm = registry.motions.get(d);
        vec2 delta = dm.position - pm.position;
        float d2 = delta.x * delta.x + delta.y * delta.y;

        if (d2 <= cfg.trigger_range_px * cfg.trigger_range_px && d2 < best_d2)
        {
            best_d2 = d2;
            best_container = d;
        }
    }

    if (!registry.motions.has(best_container))
    {
        hide_marker();
        return false;
    }

    ensure_marker();
    Motion& mm = registry.motions.get(marker);
    Motion& dm = registry.motions.get(best_container);
    mm.position = dm.position;
    mm.scale = cfg.dot_scale_px;
    mm.angle = 0.f;

    if (!input.left_clicked)
        return false;

    vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;
    if (!point_in_aabb(mouse_world, mm.position, cfg.click_aabb_px))
        return false;

    input.left_clicked = false;

    start_player_container_break(player, best_container);

    hide_marker();
    return true;
}

void ContainerBreakSystem::start_player_container_break(Entity player, Entity container)
{
    if (!registry.playerExecutions.has(player) || !registry.motions.has(player) || !registry.motions.has(container))
        return;

    PlayerExecution& pe = registry.playerExecutions.get(player);
    Motion& pm = registry.motions.get(player);
    Motion& cm = registry.motions.get(container);

    pe.active = true;
    pe.timer_ms = pe.duration_ms;
    pe.target = container;
    pe.facing = (cm.position.x >= pm.position.x) ? 1.f : -1.f;
    pe.kind = PlayerExecutionKind::ContainerBreak;

    pm.velocity = {0.f, 0.f};

    pending_player = player;
    pending_container = container;
    pending_break = true;
}
