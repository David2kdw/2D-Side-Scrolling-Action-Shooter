#include "game/execution_system.hpp"

#include "game/enemy.hpp"

#include <cmath>
#include <limits>
#include <iostream>

void ExecutionSystem::init() {
    // Lazy-create marker on first use
}

bool ExecutionSystem::point_in_aabb(vec2 p, vec2 center, vec2 size) {
    vec2 half = size * 0.5f;
    return (p.x >= center.x - half.x && p.x <= center.x + half.x &&
            p.y >= center.y - half.y && p.y <= center.y + half.y);
}

void ExecutionSystem::ensure_marker() {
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
    rr.used_texture = TEXTURE_ASSET_ID::CROSSHAIR_RED; // reuse existing red crosshair as "red dot"

    registry.executionDots.emplace(marker);
    registry.uiTags.emplace(marker);

    // Note: NOT uiTags - this is a world-space marker that lives on the enemy.
}

void ExecutionSystem::hide_marker() {
    if (!marker_alive) return;
    if (registry.executionDots.has(marker)) {
        registry.executionDots.get(marker).enemy = Entity{};
    }
    if (registry.motions.has(marker)) {
        registry.motions.get(marker).scale = {0.f, 0.f};
    }
}

bool ExecutionSystem::is_click_on_marker(Entity player, float cam_x, float cam_y) const
{
    if (!marker_alive) return false;
    if (!registry.inputs.has(player)) return false;
    if (!registry.motions.has(marker)) return false;

    const Input& input = registry.inputs.get(player);
    if (!input.left_clicked) return false;

    vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;

    const Motion& mm = registry.motions.get(marker);
    vec2 half = cfg.click_aabb_px * 0.5f;

    return (mouse_world.x >= mm.position.x - half.x && mouse_world.x <= mm.position.x + half.x &&
            mouse_world.y >= mm.position.y - half.y && mouse_world.y <= mm.position.y + half.y);
}

bool ExecutionSystem::step(float elapsed_ms, Entity player, float cam_x, float cam_y)
{
    // Update launched tags (timeout)
    for (uint i = 0; i < registry.executionLaunched.size(); ) 
    {
        Entity e = registry.executionLaunched.entities[i];
        auto& tag = registry.executionLaunched.get(e);
        tag.ms_remaining -= elapsed_ms;

        if (tag.ms_remaining <= 0.f) 
        {
            registry.executionLaunched.remove(e);

            if (registry.motions.has(e) && registry.enemies.has(e))
            {
                Enemy& enemy = registry.enemies.get(e);
                Motion& motion = registry.motions.get(e);

                if (enemy.state != EnemyState::Dead && !registry.executionKnockbacks.has(e))
                {
                    const EnemyVisuals& visuals = get_enemy_visuals(enemy.type);
                    float dir = (motion.scale.x >= 0.f) ? 1.f : -1.f;
                    motion.scale.x = visuals.walk_scale.x * dir;
                    motion.scale.y = visuals.walk_scale.y;
                }
            }

            continue;
        }
        ++i;
    }

    if (registry.playerExecutions.has(player))
    {
        PlayerExecution& pe = registry.playerExecutions.get(player);

        if (pe.active)
        {
            pe.timer_ms -= elapsed_ms;

            if (registry.motions.has(player))
            {
                Motion& pm = registry.motions.get(player);
                pm.velocity = {0.f, 0.f};
            }

            hide_marker();

            if (pe.timer_ms <= 0.f)
            {
                Entity target = pe.target;

                pe.active = false;
                pe.timer_ms = 0.f;
                pe.target = Entity{};

                if (registry.enemies.has(target) && registry.motions.has(target))
                {
                    resolve_player_execution(player, target);
                    return true;
                }
            }

            return false;
        }
    }

    if (!registry.inputs.has(player) || !registry.motions.has(player)) {
        hide_marker();
        return false;
    }

    Input& input = registry.inputs.get(player);
    Motion& pm = registry.motions.get(player);

    // Find closest executable enemy within range
    Entity best_enemy = Entity{};
    float best_d2 = std::numeric_limits<float>::infinity();

    for (Entity e : registry.enemies.entities) {
        if (!registry.enemies.has(e) || !registry.motions.has(e))
            continue;

        Enemy& enemy = registry.enemies.get(e);
        if (enemy.state == EnemyState::Dead)
            continue;

        if (!enemy_can_be_executed(e))
            continue;

        vec2 ep = registry.motions.get(e).position;
        vec2 d = ep - pm.position;
        float d2 = d.x * d.x + d.y * d.y;

        if (d2 <= cfg.trigger_range_px * cfg.trigger_range_px) 
        {
            if (d2 < best_d2) 
            {
                best_d2 = d2;
                best_enemy = e;
            }
        }
    }

    if (!registry.motions.has(best_enemy)) 
    {
        hide_marker();
        return false;
    }

    // Show / update marker on target
    ensure_marker();
    registry.executionDots.get(marker).enemy = best_enemy;

    Motion& mm = registry.motions.get(marker);
    Motion& em = registry.motions.get(best_enemy);
    mm.position = em.position;
    mm.scale = cfg.dot_scale_px;
    mm.angle = 0.f;

    // Only if click hits marker AABB
    if (!input.left_clicked)
        return false;

    vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;
    if (!point_in_aabb(mouse_world, mm.position, cfg.click_aabb_px))
        return false;

    // Consume click so precision shot / hipshot won't fire
    input.left_clicked = false;

    input.left_clicked = false;

    // Start execution animation first
    start_player_execution(player, best_enemy);

    if (audio_system) 
    {
        audio_system->play_sound("execution");
    }

    hide_marker();
    return false;
}

void ExecutionSystem::apply_execution_knockback(Entity enemy, float dir, float speed, bool kill_on_finish)
{
    if (!registry.enemies.has(enemy) || !registry.motions.has(enemy))
        return;

    if (!registry.executionKnockbacks.has(enemy))
        registry.executionKnockbacks.emplace(enemy);

    auto& kb = registry.executionKnockbacks.get(enemy);
    kb.velocity_x = dir * speed;
    kb.deceleration = cfg.knockback_deceleration;
    kb.ms_remaining = cfg.knockback_ms;
    kb.use_hit_texture = true;
    kb.kill_on_finish = kill_on_finish;

    Motion& em = registry.motions.get(enemy);
    em.velocity.x = kb.velocity_x;

    float facing = (dir >= 0.f) ? -1.f : 1.f;
    em.scale.x = std::abs(em.scale.x) * facing;

    if (registry.enemies.has(enemy)) 
    {
        registry.enemies.get(enemy).state = EnemyState::Stunned;
    }
}

void ExecutionSystem::apply_execution_aoe(Entity player, Entity primary_enemy, float dir, bool kill_on_finish)
{
    if (!registry.motions.has(player) || !registry.motions.has(primary_enemy))
        return;

    const vec2 player_pos = registry.motions.get(player).position;
    const vec2 center = registry.motions.get(primary_enemy).position;
    const float radius2 = cfg.shock_radius_px * cfg.shock_radius_px;

    for (Entity e : registry.enemies.entities)
    {
        if (!registry.enemies.has(e) || !registry.motions.has(e))
            continue;

        Enemy& enemy = registry.enemies.get(e);
        if (enemy.state == EnemyState::Dead)
            continue;

        vec2 ep = registry.motions.get(e).position;
        vec2 d = ep - center;
        float dist2 = d.x * d.x + d.y * d.y;

        if (dist2 > radius2)
            continue;

        vec2 rel_to_player = ep - player_pos;
        if (rel_to_player.x * dir < 0.f)
            continue;

        // all enemy get same damage
        bool this_enemy_should_die = false;
        if (registry.health.has(e))
        {
            Health& hp = registry.health.get(e);
            hp.hp -= cfg.damage;
            if (hp.hp <= 0.f)
            {
                hp.hp = 0.f;
                this_enemy_should_die = true;
            }
        }

        // release the states of stun
        if (registry.staggers.has(e))
        {
            auto& st = registry.staggers.get(e);
            st.in_stagger_stun = false;
            st.stunned_time = 0.f;
        }

        if (registry.enemies.has(e))
        {
            registry.enemies.get(e).state = EnemyState::Stunned;
        }

        float speed = (e == primary_enemy) ? cfg.main_knockback_speed
                                           : cfg.aoe_knockback_speed;

        apply_execution_knockback(e, dir, speed, this_enemy_should_die);
    }
}

void ExecutionSystem::start_player_execution(Entity player, Entity enemy)
{
    if (!registry.playerExecutions.has(player) || !registry.motions.has(player) || !registry.motions.has(enemy))
        return;

    PlayerExecution& pe = registry.playerExecutions.get(player);
    Motion& pm = registry.motions.get(player);
    Motion& em = registry.motions.get(enemy);

    pe.active = true;
    pe.timer_ms = pe.duration_ms;
    pe.target = enemy;
    pe.facing = (em.position.x >= pm.position.x) ? 1.f : -1.f;
    pe.kind = PlayerExecutionKind::EnemyExecution;

    pm.velocity = {0.f, 0.f};
}

void ExecutionSystem::resolve_player_execution(Entity player, Entity enemy)
{
    if (!registry.motions.has(player) || !registry.motions.has(enemy))
        return;
    if (!registry.enemies.has(enemy))
        return;

    Enemy& enemy_comp = registry.enemies.get(enemy);
    if (enemy_comp.state == EnemyState::Dead)
        return;

    Motion& pm = registry.motions.get(player);
    Motion& em = registry.motions.get(enemy);

    if (registry.skill_q.has(player))
    {
        Skill_Q& q = registry.skill_q.get(player);
        q.current_charge = std::min(q.max_charge,
                                    q.current_charge + cfg.q_charge_gain_on_execution);
    }

    if (registry.eliteEnemyStates.has(enemy))
    {
        EliteEnemyState& elite_state = registry.eliteEnemyStates.get(enemy);
        if (elite_state.kneeling && registry.health.has(enemy))
        {
            Health& hp = registry.health.get(enemy);
            hp.hp -= elite_state.execution_damage;
            if (hp.hp <= 0.f)
            {
                hp.hp = 0.f;
                enemy_finalize_death(enemy);
            }
            else
            {
                enemy_recover_from_kneel(enemy);
            }
            return;
        }
    }

    float knock_dir = (em.position.x >= pm.position.x) ? 1.f : -1.f;

    if (!registry.executionLaunched.has(enemy))
        registry.executionLaunched.emplace(enemy);
    registry.executionLaunched.get(enemy).ms_remaining = cfg.launched_tag_ms;

    apply_execution_aoe(player, enemy, knock_dir, false);
}
