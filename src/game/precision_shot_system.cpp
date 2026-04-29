#include "game/precision_shot_system.hpp"
#include "game/collision_mesh.hpp"
#include <cmath>
#include <vector>
#include <iostream>

bool PrecisionShotSystem::point_in_aabb(vec2 p, vec2 center, vec2 size)
{
    return std::abs(p.x - center.x) <= size.x * 0.5f &&
           std::abs(p.y - center.y) <= size.y * 0.5f;
}

namespace {
Entity ensure_elite_marker_entity(TEXTURE_ASSET_ID texture, vec2 scale)
{
    Entity marker = Entity{};
    Motion& motion = registry.motions.emplace(marker);
    motion.position = {0.f, 0.f};
    motion.velocity = {0.f, 0.f};
    motion.scale = {0.f, 0.f};
    motion.angle = 0.f;

    registry.renderRequests.insert(marker, {
        texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    registry.uiTags.emplace(marker);

    return marker;
}

bool elite_zone_hit(const Motion& motion, const EnemyWeakpointZone& zone, vec2 point)
{
    bool active = zone.enabled && (zone.kind == EnemyWeakpointKind::Head || zone.hp > 0.f);
    return active &&
           std::abs(point.x - (motion.position.x + zone.offset.x)) <= zone.size.x * 0.5f &&
           std::abs(point.y - (motion.position.y + zone.offset.y)) <= zone.size.y * 0.5f;
}
}

vec2 PrecisionShotSystem::mouse_world(Entity player, float cam_x, float cam_y)
{
    if (!registry.inputs.has(player)) return {0.f, 0.f};
    const Input& in = registry.inputs.get(player);
    return vec2(cam_x, cam_y) + in.mouse_screen;
}

bool PrecisionShotSystem::pick_destructible_along_segment(vec2 origin, vec2 end, Entity& out_destructible, vec2& out_hit_point) const
{
    out_destructible = Entity{};
    float best_t = 1e9f;
    bool found = false;

    for (Entity d : registry.destructibles.entities)
    {
        if (!registry.destructibles.has(d)) continue;
        if (!registry.motions.has(d) || !registry.hitbox.has(d)) continue;
        if (!registry.health.has(d)) continue;

        const Motion& dm = registry.motions.get(d);
        const Hitbox& hb = registry.hitbox.get(d);

        float t = 0.f;
        vec2 hit_point{};
        if (segment_aabb_first_hit(origin, end, dm.position, hb.size, t, hit_point))
        {
            if (t < best_t)
            {
                best_t = t;
                out_destructible = d;
                out_hit_point = hit_point;
                found = true;
            }
        }
    }

    return found;
}

bool PrecisionShotSystem::pick_target_at_point(vec2 p, Entity& out_enemy, EnemyHitPart& out_hit_part) const
{
    out_enemy = Entity{};
    out_hit_part = EnemyHitPart::Body;

    Entity best_body = Entity{};

    // Enemy
    for (Entity enemy : registry.enemies.entities)
    {
        if (!registry.enemies.has(enemy)) continue;
        if (!registry.motions.has(enemy) || !registry.hitbox.has(enemy)) continue;

        const Enemy& e = registry.enemies.get(enemy);
        if (e.state == EnemyState::Dead) continue;

        const Motion& em = registry.motions.get(enemy);
        const Hitbox& hb = registry.hitbox.get(enemy);

        if (registry.eliteWeakpoints.has(enemy))
        {
            const EliteWeakpoints& elite = registry.eliteWeakpoints.get(enemy);
            if (elite_zone_hit(em, elite.left_leg, p))
            {
                out_enemy = enemy;
                out_hit_part = EnemyHitPart::LeftLeg;
                return true;
            }
            if (elite_zone_hit(em, elite.right_leg, p))
            {
                out_enemy = enemy;
                out_hit_part = EnemyHitPart::RightLeg;
                return true;
            }
            if (elite_zone_hit(em, elite.head, p))
            {
                out_enemy = enemy;
                out_hit_part = EnemyHitPart::Head;
                return true;
            }
        }

        if (registry.weakpoints.has(enemy)) 
        {
            const Weakpoint& wp = registry.weakpoints.get(enemy);
            vec2 wp_center = em.position + wp.offset;
            if (point_in_aabb(p, wp_center, wp.size)) 
            {
                out_enemy = enemy;
                out_hit_part = EnemyHitPart::Weakpoint;
                return true;
            }
        }

        bool body_hit = false;

        if (registry.polygonHitboxes.has(enemy)) 
        {
            const PolygonHitbox& poly = registry.polygonHitboxes.get(enemy);
            if (poly.enabled && poly.local_points.size() >= 3) 
            {
                std::vector<vec2> world_poly = get_world_polygon(em, poly);
                body_hit = point_in_polygon(p, world_poly);
            }
        }

        // fallback
        if (!body_hit) 
        {
            body_hit = point_in_aabb(p, em.position, hb.size);
        }

        if (body_hit) 
        {
            best_body = enemy;
        }
    }

    if ((unsigned int)best_body != 0) {
        out_enemy = best_body;
        out_hit_part = EnemyHitPart::Body;
        return true;
    }

    return false;
}

bool PrecisionShotSystem::pick_boss_target_along_segment(vec2 origin, vec2 end, BossPrecisionHit& out_hit) const
{
    out_hit = BossPrecisionHit{};

    auto try_hit = [&](Entity boss, bool is_core_target) 
    {
        if (!registry.motions.has(boss) || !registry.hitbox.has(boss)) 
        {
            return;
        }

        const Motion& em = registry.motions.get(boss);
        const Hitbox& hb = registry.hitbox.get(boss);

        float t = 0.f;
        vec2 hit_point{};
        const vec2 center = em.position + hb.offset;

        bool hitOrNot = segment_aabb_first_hit(origin, end, center, hb.size, t, hit_point);
        if (hitOrNot)
        {
            if (t >= 0.f && t < out_hit.t) 
            {
                out_hit.hit = true;
                out_hit.is_core = is_core_target;
                out_hit.entity = boss;
                out_hit.t = t;
                out_hit.hit_point = hit_point;
            }
        }
    };

    for (Entity father : registry.bossFathers.entities) 
    {
        if (registry.bossFathers.has(father)) 
        {
            try_hit(father, false);
        }
    }

    for (Entity son : registry.bossChildCores.entities) 
    {
        if (registry.bossChildCores.has(son)) 
        {
            try_hit(son, true);
        }
    }

    return out_hit.hit;
}

void PrecisionShotSystem::update_elite_weakpoint_markers(bool aiming) const
{
    for (Entity enemy : registry.eliteWeakpoints.entities)
    {
        if (!registry.eliteWeakpoints.has(enemy)) continue;

        if (!registry.eliteWeakpointMarkers.has(enemy))
            registry.eliteWeakpointMarkers.emplace(enemy);
        EliteWeakpointMarkers& markers = registry.eliteWeakpointMarkers.get(enemy);

        if ((unsigned int)markers.left_marker == 0 || !registry.motions.has(markers.left_marker)) {
            markers.left_marker = ensure_elite_marker_entity(cfg.elite_weakpoint_marker_texture, cfg.elite_weakpoint_marker_scale);
        }
        if ((unsigned int)markers.right_marker == 0 || !registry.motions.has(markers.right_marker)) {
            markers.right_marker = ensure_elite_marker_entity(cfg.elite_weakpoint_marker_texture, cfg.elite_weakpoint_marker_scale);
        }

        auto hide_marker = [](Entity marker) {
            if (registry.motions.has(marker)) {
                registry.motions.get(marker).scale = {0.f, 0.f};
            }
        };

        if (!registry.enemies.has(enemy) || !registry.motions.has(enemy)) {
            hide_marker(markers.left_marker);
            hide_marker(markers.right_marker);
            continue;
        }

        const Enemy& enemy_comp = registry.enemies.get(enemy);
        const Motion& enemy_motion = registry.motions.get(enemy);
        const EliteWeakpoints& elite = registry.eliteWeakpoints.get(enemy);

        bool visible = aiming && enemy_comp.state != EnemyState::Dead && !registry.executionLaunched.has(enemy);
        auto sync_marker = [&](Entity marker, const EnemyWeakpointZone& zone) {
            if (!registry.motions.has(marker)) return;
            Motion& marker_motion = registry.motions.get(marker);
            if (!visible || !zone.enabled || !zone.show_marker || zone.hp <= 0.f) {
                marker_motion.scale = {0.f, 0.f};
                return;
            }
            marker_motion.position = enemy_motion.position + zone.offset;
            marker_motion.scale = cfg.elite_weakpoint_marker_scale;
        };

        sync_marker(markers.left_marker, elite.left_leg);
        sync_marker(markers.right_marker, elite.right_leg);
    }
}

// hitmark - miss
void PrecisionShotSystem::spawn_hit_fx(vec2 p) const
{
    Entity fx = Entity{};

    Motion& m = registry.motions.emplace(fx);
    m.position = p;
    m.scale = cfg.hit_fx_scale;

    registry.renderRequests.insert(fx, {
        cfg.hit_fx_texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    TimedDestroy& td = registry.timedDestroys.emplace(fx);
    td.ms_remaining = cfg.hit_fx_lifetime_ms;
}

// hitmark - on target
void PrecisionShotSystem::spawn_hit_enemy_fx(vec2 p) const
{
    Entity precision_fx = Entity();

    Motion& pm = registry.motions.emplace(precision_fx);
    pm.position = p;
    pm.scale = cfg.hit_fx_scale;

    registry.renderRequests.insert(precision_fx, {
        cfg.hit_fx_texture_enemy,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    TimedDestroy& tdp = registry.timedDestroys.emplace(precision_fx);
    tdp.ms_remaining = cfg.hit_fx_lifetime_ms;
}

// hitmark - on weakpoint
void PrecisionShotSystem::spawn_hit_enemy_wp_fx(vec2 p) const
{
    Entity precision_fx = Entity();

    Motion& pm = registry.motions.emplace(precision_fx);
    pm.position = p;
    pm.scale = cfg.hit_fx_scale;

    registry.renderRequests.insert(precision_fx, {
        cfg.hit_fx_texture_enemy_wp,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    TimedDestroy& tdp = registry.timedDestroys.emplace(precision_fx);
    tdp.ms_remaining = cfg.hit_fx_lifetime_ms;
}

void PrecisionShotSystem::step(float elapsed_ms, Entity player, bool aiming, float cam_x, float cam_y, bool can_fire)
{

    Player& player_component = registry.players.get(player);
    update_elite_weakpoint_markers(aiming);
    std::vector<Entity> to_remove;
    for (Entity e : registry.timedDestroys.entities) 
    {
        if (!registry.timedDestroys.has(e)) continue;
        TimedDestroy& td = registry.timedDestroys.get(e);
        td.ms_remaining -= elapsed_ms;
        if (td.ms_remaining <= 0.f) to_remove.push_back(e);
    }
    for (Entity e : to_remove) 
    {
        registry.remove_all_components_of(e);
    }

    if (!aiming) 
        return;
    if (!registry.inputs.has(player)) 
        return;

    Input& in = registry.inputs.get(player);
    if (!in.left_clicked) return;

    vec2 raw_target = mouse_world(player, cam_x, cam_y);
    vec2 p = resolve_blocked_precision_point(player, raw_target);

    if (!can_fire) 
    {
        in.left_clicked = false;
        return;
    }

    if (!registry.weaponStates.has(player)) 
    {
        in.left_clicked = false;
        return;
    }

    const WeaponState& ws = registry.weaponStates.get(player);

    switch (ws.current)
    {
        case PrecisionWeaponType::Pistol:
            fire_pistol(player, raw_target, p);
            break;

        case PrecisionWeaponType::Shotgun:
            fire_shotgun(player, raw_target, p);
            break;

        case PrecisionWeaponType::Magnum:
            fire_magnum(player, raw_target, p);
            break;
    }

    in.left_clicked = false;
}

bool PrecisionShotSystem::segment_aabb_first_hit(vec2 origin, vec2 end, vec2 box_center, vec2 box_size, float& out_t, vec2& out_hit_point) 
{
    vec2 dir = end - origin;

    vec2 half = box_size * 0.5f;
    vec2 bmin = box_center - half;
    vec2 bmax = box_center + half;

    float tmin = 0.f;
    float tmax = 1.f;

    // X slab
    if (std::abs(dir.x) < EPS) 
    {
        if (origin.x < bmin.x || origin.x > bmax.x) 
        {
            return false;
        }
    } 
    else 
    {
        float inv = 1.f / dir.x;
        float t1 = (bmin.x - origin.x) * inv;
        float t2 = (bmax.x - origin.x) * inv;
        if (t1 > t2) 
            std::swap(t1, t2);

        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) 
            return false;
    }

    // Y slab
    if (std::abs(dir.y) < EPS) 
    {
        if (origin.y < bmin.y || origin.y > bmax.y) 
        {
            return false;
        }
    } else {
        float inv = 1.f / dir.y;
        float t1 = (bmin.y - origin.y) * inv;
        float t2 = (bmax.y - origin.y) * inv;
        if (t1 > t2) 
            std::swap(t1, t2);

        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) 
            return false;
    }

    out_t = tmin;
    out_hit_point = origin + dir * tmin;
    return true;
}

vec2 PrecisionShotSystem::resolve_blocked_precision_point(Entity player, vec2 target_world) const
{
    if (!registry.motions.has(player))
        return target_world;

    const Motion& pm = registry.motions.get(player);

    vec2 origin = pm.position;

    float best_t = 1.f;
    vec2 best_point = target_world;
    bool blocked = false;

    for (Entity plat : registry.platforms.entities)
    {
        if (!registry.motions.has(plat) || !registry.hitbox.has(plat))
            continue;

        const Motion& m = registry.motions.get(plat);
        const Hitbox& hb = registry.hitbox.get(plat);

        float t = 1.f;
        vec2 hit_point{0.f, 0.f};

        if (segment_aabb_first_hit(origin, target_world, m.position, hb.size, t, hit_point))
        {
            if (t >= 0.f && t < best_t)
            {
                best_t = t;
                best_point = hit_point;
                blocked = true;
            }
        }
    }

    return blocked ? best_point : target_world;
}

void PrecisionShotSystem::apply_weapon_knockback(
    Entity enemy,
    float dir,
    float speed,
    float duration_ms,
    float deceleration,
    bool kill_on_finish
) const
{
    if (!registry.enemies.has(enemy) || !registry.motions.has(enemy))
        return;

    if (!registry.executionKnockbacks.has(enemy))
        registry.executionKnockbacks.emplace(enemy);

    auto& kb = registry.executionKnockbacks.get(enemy);
    kb.velocity_x = dir * speed;
    kb.deceleration = deceleration;
    kb.ms_remaining = duration_ms;
    kb.use_hit_texture = true;
    kb.kill_on_finish = false;
    kb.kill_on_finish = kill_on_finish;

    Motion& em = registry.motions.get(enemy);
    em.velocity.x = kb.velocity_x;

    float facing = (dir >= 0.f) ? -1.f : 1.f;
    em.scale.x = std::abs(em.scale.x) * facing;

    registry.enemies.get(enemy).state = EnemyState::Stunned;
}

void PrecisionShotSystem::fire_single_precision_hit(
    Entity player,
    vec2 raw_target,
    vec2 resolved_target,
    float damage,
    bool allow_execution_stagger
) const
{
    Motion& pm = registry.motions.get(player);
    BossPrecisionHit boss_hit{};

    if (boss_system != nullptr && pick_boss_target_along_segment(pm.position, raw_target, boss_hit))
    {
        if (boss_hit.is_core) 
        {
            boss_system->apply_core_damage(damage);
        } 
        else 
        {
            boss_system->apply_father_damage(damage);
        }

        spawn_hit_fx(boss_hit.hit_point);
        return;
    }

    Entity hit_enemy{};
    EnemyHitPart hit_part = EnemyHitPart::Body;

    if (pick_target_at_point(resolved_target, hit_enemy, hit_part))
    {
        DamageResult damageResult = enemy_on_aim_hit_ex(
            hit_enemy,
            damage,
            hit_part,
            player,
            allow_execution_stagger
        );

        if (damageResult.applied)
        {
            try_apply_yingxuan_mark(player, hit_enemy, hit_part, damageResult);

            if (damageResult.stunned && audio_system) {
                audio_system->play_sound("stun");
            }

            if (hit_part != EnemyHitPart::Body) {
                spawn_hit_enemy_wp_fx(resolved_target);
            } else {
                spawn_hit_enemy_fx(resolved_target);
            }
        }
        else
        {
            spawn_hit_fx(resolved_target);
        }

        return;
    }

    Entity hit_destructible{};
    vec2 hit_point{};
    bool destructible_hit = pick_destructible_along_segment(pm.position, raw_target, hit_destructible, hit_point);

    float best_platform_t = 1e9f;
    bool platform_hit = false;

    for (Entity plat : registry.platforms.entities)
    {
        if (!registry.motions.has(plat) || !registry.hitbox.has(plat))
            continue;

        const Motion& m = registry.motions.get(plat);
        const Hitbox& hb = registry.hitbox.get(plat);

        float t = 0.f;
        vec2 platform_hit_point{};
        if (segment_aabb_first_hit(pm.position, raw_target, m.position, hb.size, t, platform_hit_point))
        {
            if (t >= 0.f && t < best_platform_t)
            {
                best_platform_t = t;
                platform_hit = true;
            }
        }
    }

    if (destructible_hit)
    {
        float destructible_t = 1e9f;
        vec2 dir = raw_target - pm.position;
        float denom = std::abs(dir.x) > std::abs(dir.y) ? dir.x : dir.y;

        if (std::abs(denom) > EPS)
        {
            if (std::abs(dir.x) > std::abs(dir.y))
                destructible_t = (hit_point.x - pm.position.x) / dir.x;
            else
                destructible_t = (hit_point.y - pm.position.y) / dir.y;
        }

        bool visible_before_platform = (!platform_hit || destructible_t <= best_platform_t + 1e-4f);

        if (visible_before_platform)
        {
            destructible_apply_damage(hit_destructible, damage, audio_system);
            spawn_hit_fx(hit_point);
        }
    }
}

void PrecisionShotSystem::fire_pistol(Entity player, vec2 raw_target, vec2 resolved_target) const
{
    if (!registry.weaponStates.has(player)) return;
    const WeaponState& ws = registry.weaponStates.get(player);

    fire_single_precision_hit(player, raw_target, resolved_target, ws.pistol_damage, true);
}

void PrecisionShotSystem::fire_shotgun(Entity player, vec2 raw_target, vec2 resolved_target) const
{
    if (!registry.weaponStates.has(player)) return;
    const WeaponState& ws = registry.weaponStates.get(player);

    const int pellet_count = std::max(1, ws.shotgun_pellet_count);
    const float r = ws.shotgun_spread_radius_px;

    Motion& pm = registry.motions.get(player);

    for (int i = 0; i < pellet_count; ++i)
    {
        float t = (pellet_count == 1) ? 0.f : (float)i / (float)(pellet_count - 1);
        float ox = (t - 0.5f) * 2.f * r;

        float oy = 0.f;
        if (i % 3 == 1) oy = -0.20f * r;
        if (i % 3 == 2) oy =  0.20f * r;

        vec2 pellet_target = resolved_target + vec2(ox, oy);

        BossPrecisionHit boss_hit{};

        if (boss_system != nullptr && pick_boss_target_along_segment(pm.position, raw_target, boss_hit))
        {
            if (boss_hit.is_core) 
            {
                boss_system->apply_core_damage(ws.shotgun_pellet_damage);
            } 
            else 
            {
                boss_system->apply_father_damage(ws.shotgun_pellet_damage);
            }

            spawn_hit_fx(boss_hit.hit_point);
            continue;
        }

        Entity hit_enemy{};
        EnemyHitPart hit_part = EnemyHitPart::Body;

        if (pick_target_at_point(pellet_target, hit_enemy, hit_part))
        {
            DamageResult damageResult = enemy_on_aim_hit_ex(
                hit_enemy,
                ws.shotgun_pellet_damage,
                hit_part,
                player,
                false,
                false
            );

            if (damageResult.applied)
            {
                Motion& em = registry.motions.get(hit_enemy);
                float dir = (em.position.x >= pm.position.x) ? 1.f : -1.f;

                apply_weapon_knockback(
                    hit_enemy,
                    dir,
                    ws.shotgun_knockback_speed,
                    ws.shotgun_knockback_ms,
                    ws.shotgun_knockback_deceleration,
                    damageResult.killed
                );

                if (hit_part != EnemyHitPart::Body) {
                    spawn_hit_enemy_wp_fx(pellet_target);
                } else {
                    spawn_hit_enemy_fx(pellet_target);
                }
            }
            else
            {
                spawn_hit_fx(pellet_target);
            }

            continue;
        }

        fire_single_precision_hit(player, raw_target, pellet_target, ws.shotgun_pellet_damage, false);
    }
}

void PrecisionShotSystem::fire_magnum(Entity player, vec2 raw_target, vec2 resolved_target) const
{
    if (!registry.weaponStates.has(player)) return;
    const WeaponState& ws = registry.weaponStates.get(player);

    Motion& pm = registry.motions.get(player);
    BossPrecisionHit boss_hit{};

    if (boss_system != nullptr && pick_boss_target_along_segment(pm.position, raw_target, boss_hit))
    {
        if (boss_hit.is_core) 
        {
            boss_system->apply_core_damage(ws.magnum_damage);
        } 
        else 
        {
            boss_system->apply_father_damage(ws.magnum_damage);
        }

        spawn_hit_fx(boss_hit.hit_point);
        return;
    }

    Entity hit_enemy{};
    EnemyHitPart hit_part = EnemyHitPart::Body;

    if (pick_target_at_point(resolved_target, hit_enemy, hit_part))
    {
        DamageResult damageResult = enemy_on_aim_hit_ex(
            hit_enemy,
            ws.magnum_damage,
            hit_part,
            player,
            false,
            false
        );

        if (damageResult.applied)
        {
            Motion& em = registry.motions.get(hit_enemy);
            float dir = (em.position.x >= pm.position.x) ? 1.f : -1.f;

            apply_weapon_knockback(
                hit_enemy,
                dir,
                ws.magnum_knockback_speed,
                ws.magnum_knockback_ms,
                ws.magnum_knockback_deceleration,
                damageResult.killed
            );

            if (hit_part != EnemyHitPart::Body) {
                spawn_hit_enemy_wp_fx(resolved_target);
            } else {
                spawn_hit_enemy_fx(resolved_target);
            }
        }
        else
        {
            spawn_hit_fx(resolved_target);
        }

        return;
    }

    fire_single_precision_hit(player, raw_target, resolved_target, ws.magnum_damage, false);
}

void PrecisionShotSystem::try_apply_yingxuan_mark(
    Entity player,
    Entity enemy,
    EnemyHitPart hit_part,
    const DamageResult& damageResult
) const
{
    if (!registry.characterIdentities.has(player)) {
        return;
    }

    if (registry.characterIdentities.get(player).type != CharacterType::Yingxuan) {
        return;
    }

    if (hit_part == EnemyHitPart::Body) {
        return;
    }

    if (!damageResult.applied) {
        return;
    }

    if (!talisman_sys.consume(player, 1)) {
        return;
    }

    if (registry.yingxuanMarkedTargets.has(enemy)) {
        auto& mark = registry.yingxuanMarkedTargets.get(enemy);
        mark.source_player = player;
        mark.timer_ms = 1500.f;
        mark.dash_followup_available = false;
    } else {
        auto& mark = registry.yingxuanMarkedTargets.emplace(enemy);
        mark.source_player = player;
        mark.timer_ms = 1500.f;
        mark.dash_followup_available = false;
    }

    if (registry.yingxuanStuns.has(enemy)) {
        registry.yingxuanStuns.get(enemy).timer_ms =
            std::max(registry.yingxuanStuns.get(enemy).timer_ms, 800.f);
    } else {
        auto& stun = registry.yingxuanStuns.emplace(enemy);
        stun.timer_ms = 800.f;
    }

    if (registry.enemies.has(enemy)) {
        Enemy& enemy_comp = registry.enemies.get(enemy);
        if (enemy_comp.state != EnemyState::Dead) {
            enemy_comp.state = EnemyState::Stunned;
        }
    }

    if (registry.staggers.has(enemy)) {
        Stagger& st = registry.staggers.get(enemy);
        st.stunned_time = std::max(st.stunned_time, 0.8f);
    }
}
