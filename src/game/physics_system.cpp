#include "game/physics_system.hpp"
#include <algorithm>

#include "enemy.hpp"
#include "game/boss_system.hpp"
#include "game/destructible.hpp"
#include "game/collision_mesh.hpp"

bool aabb_overlap(vec2 pos1, vec2 size1, vec2 pos2, vec2 size2)
{
    return (pos1.x - size1.x * 0.5f <= pos2.x + size2.x * 0.5f + EPS &&
            pos1.x + size1.x * 0.5f >= pos2.x - size2.x * 0.5f - EPS &&
            pos1.y - size1.y * 0.5f <= pos2.y + size2.y * 0.5f + EPS &&
            pos1.y + size1.y * 0.5f >= pos2.y - size2.y * 0.5f - EPS);
}

bool circle_aabb_overlap(vec2 c, float radius, vec2 aabb_center, vec2 aabb_size) {
    vec2 half = aabb_size * 0.5f;

    float closest_x = std::max(aabb_center.x - half.x, std::min(c.x, aabb_center.x + half.x));
    float closest_y = std::max(aabb_center.y - half.y, std::min(c.y, aabb_center.y + half.y));
    float dx = c.x - closest_x;
    float dy = c.y - closest_y;
    return dx * dx + dy * dy <= radius * radius + EPS;
}

bool is_on_ground(Entity entity)
{
    if (!registry.hitbox.has(entity) || !registry.motions.has(entity)) return false;

    Hitbox &col = registry.hitbox.get(entity);
    Motion &motion = registry.motions.get(entity);

    vec2 size = col.size;
    float bottom = motion.position.y + size.y * 0.5f;

    for (Entity plat_e : registry.platforms.entities) {
        if (!registry.hitbox.has(plat_e) || !registry.motions.has(plat_e)) continue;

        Hitbox &plat_col = registry.hitbox.get(plat_e);
        Motion &plat_motion = registry.motions.get(plat_e);

        float plat_top = plat_motion.position.y - plat_col.size.y * 0.5f;

        bool x_overlap = (motion.position.x - size.x * 0.5f <= plat_motion.position.x + plat_col.size.x * 0.5f + EPS &&
                          motion.position.x + size.x * 0.5f >= plat_motion.position.x - plat_col.size.x * 0.5f - EPS);

        if (x_overlap && std::abs(bottom - plat_top) <= 2.f) {
            return true;
        }
    }

    return false;
}

bool wall_ahead(Entity entity, float dir)
{
    if (!registry.hitbox.has(entity) || !registry.motions.has(entity)) return false;

    Hitbox &col = registry.hitbox.get(entity);
    Motion &motion = registry.motions.get(entity);

    vec2 probe_size = {4.f, col.size.y * 0.8f};
    vec2 probe_pos = motion.position;
    probe_pos.x += dir * (col.size.x * 0.6f + probe_size.x * 0.5f);

    for (Entity plat_e : registry.platforms.entities) {
        if (!registry.hitbox.has(plat_e) || !registry.motions.has(plat_e)) continue;

        Hitbox &plat_col = registry.hitbox.get(plat_e);
        Motion &plat_motion = registry.motions.get(plat_e);

        if (aabb_overlap(probe_pos, probe_size, plat_motion.position, plat_col.size)) {
            return true;
        }
    }

    return false;
}

void resolve_platform_collisions(Entity entity)
{
    if (!registry.hitbox.has(entity) || !registry.motions.has(entity)) return;

    Hitbox &col = registry.hitbox.get(entity);
    Motion &motion = registry.motions.get(entity);

    vec2 size = col.size;

    for (Entity plat_e : registry.platforms.entities) {
        if (!registry.hitbox.has(plat_e) || !registry.motions.has(plat_e)) continue;

        Hitbox &plat_col = registry.hitbox.get(plat_e);
        Motion &plat_motion = registry.motions.get(plat_e);

        vec2 plat_pos = plat_motion.position;
        vec2 plat_size = plat_col.size;

        if (aabb_overlap(motion.position, size, plat_pos, plat_size)) {
            float overlap_top = (motion.position.y + size.y * 0.5f) - (plat_pos.y - plat_size.y * 0.5f);
            float overlap_bottom = (plat_pos.y + plat_size.y * 0.5f) - (motion.position.y - size.y * 0.5f);
            float overlap_left = (motion.position.x + size.x * 0.5f) - (plat_pos.x - plat_size.x * 0.5f);
            float overlap_right = (plat_pos.x + plat_size.x * 0.5f) - (motion.position.x - size.x * 0.5f);

            float min_overlap = std::min({overlap_left, overlap_right, overlap_top, overlap_bottom});

            if (min_overlap == overlap_top && motion.velocity.y >= 0.f) {
                // Landing on top
                motion.position.y = plat_pos.y - plat_size.y * 0.5f - size.y * 0.5f;
                motion.velocity.y = 0.f;
                if (registry.players.has(entity)) {
                    registry.players.get(entity).is_grounded = true;
                }
            } else if (min_overlap == overlap_bottom && motion.velocity.y < 0.f) {
                // Head bump
                motion.position.y = plat_pos.y + plat_size.y * 0.5f + size.y * 0.5f;
                motion.velocity.y = 0.f;
            } else if (min_overlap == overlap_left) {
                motion.position.x = plat_pos.x - plat_size.x * 0.5f - size.x * 0.5f;
            } else if (min_overlap == overlap_right) {
                motion.position.x = plat_pos.x + plat_size.x * 0.5f + size.x * 0.5f;
            }
        }
    }
}

void resolve_bullet_collisions(Entity bullet, AudioSystem* audio_system, BossSystem* boss_system) {
    if (!registry.projectiles.has(bullet) || !registry.motions.has(bullet)) {
        return;
    }

    Motion& bullet_motion = registry.motions.get(bullet);
    Projectile& projectile = registry.projectiles.get(bullet);
    Damage& damage = registry.damage.get(bullet);
    float radius = projectile.hitbox;

    if (!registry.swordRainProjectiles.has(bullet)) {
        for (Entity platform : registry.platforms.entities) {
            if (!registry.motions.has(platform) || !registry.hitbox.has(platform)) {
                continue;
            }
            Motion& platform_motion = registry.motions.get(platform);
            Hitbox& platform_hitbox = registry.hitbox.get(platform);

            if (circle_aabb_overlap(bullet_motion.position, radius, platform_motion.position, platform_hitbox.size)) {
                registry.remove_all_components_of(bullet);
                return;
            }
        }
    }

    for (Entity enemy : registry.enemies.entities) {
        if (!registry.motions.has(enemy)|| !registry.hitbox.has(enemy)) {
            continue;
        }
        Enemy& e = registry.enemies.get(enemy);
        if (e.state == EnemyState::Dead) continue;
        Motion& enemy_motion = registry.motions.get(enemy);
        Hitbox& enemy_hitbox = registry.hitbox.get(enemy);

        bool hit_enemy = false;

        if (registry.polygonHitboxes.has(enemy)) 
        {
            PolygonHitbox& poly = registry.polygonHitboxes.get(enemy);
            if (poly.enabled && poly.local_points.size() >= 3) 
            {
                std::vector<vec2> world_poly = get_world_polygon(enemy_motion, poly);
                hit_enemy = circle_vs_polygon(bullet_motion.position, radius, world_poly);
            }
        }

        // fallback：if there is no poly then AABB
        if (!hit_enemy) 
        {
            hit_enemy = circle_aabb_overlap(bullet_motion.position, radius, enemy_motion.position, enemy_hitbox.size);
        }

        if (hit_enemy) 
        {
            enemy_on_bullet_hit(enemy, damage.dmg, bullet);
            registry.remove_all_components_of(bullet);
            return;
        }
    }

    if (boss_system != nullptr) {
        for (Entity father : registry.bossFathers.entities) {
            if (!registry.bossFathers.has(father) || !registry.motions.has(father) || !registry.hitbox.has(father)) {
                continue;
            }

            Motion& father_motion = registry.motions.get(father);
            Hitbox& father_hitbox = registry.hitbox.get(father);
            const vec2 father_center = father_motion.position + father_hitbox.offset;

            if (circle_aabb_overlap(bullet_motion.position, radius, father_center, father_hitbox.size)) {
                boss_system->apply_father_damage(damage.dmg);
                registry.remove_all_components_of(bullet);
                return;
            }
        }

        for (Entity core : registry.bossChildCores.entities) {
            if (!registry.bossChildCores.has(core) || !registry.motions.has(core) || !registry.hitbox.has(core)) {
                continue;
            }

            Motion& core_motion = registry.motions.get(core);
            Hitbox& core_hitbox = registry.hitbox.get(core);
            const vec2 core_center = core_motion.position + core_hitbox.offset;

            if (circle_aabb_overlap(bullet_motion.position, radius, core_center, core_hitbox.size)) {
                boss_system->apply_core_damage(damage.dmg);
                registry.remove_all_components_of(bullet);
                return;
            }
        }
    }

    for (Entity d : registry.destructibles.entities) {
        if (!registry.motions.has(d) || !registry.hitbox.has(d) || !registry.destructibles.has(d)) {
            continue;
        }
        Motion& dm = registry.motions.get(d);
        Hitbox& dh = registry.hitbox.get(d);

        if (circle_aabb_overlap(bullet_motion.position, radius, dm.position, dh.size)) {
            destructible_apply_damage(d, damage.dmg, audio_system);
            registry.remove_all_components_of(bullet);
            return;
        }
    }

}

void PhysicsSystem::step(float elapsed_ms)
{
    float dt = elapsed_ms / 1000.f;

    for (Entity e : registry.physics.entities) {
        if (!registry.physics.has(e) || !registry.motions.has(e) || !registry.hitbox.has(e)) continue;

        if (registry.players.has(e)) {
            registry.players.get(e).is_grounded = false;
        }

        Motion &motion = registry.motions.get(e);
        Physics &physics = registry.physics.get(e);

        motion.velocity.y += physics.gravity * dt;
        motion.velocity.y = std::min(motion.velocity.y, physics.max_fall_speed);

        motion.position += motion.velocity * dt;

        resolve_platform_collisions(e);
    }

    for (unsigned int i = 0; i < registry.projectiles.size();) {
        const Entity bullet = registry.projectiles.entities[i];
        const unsigned int projectile_count_before = static_cast<unsigned int>(registry.projectiles.size());

        if (registry.motions.has(bullet)) {
            resolve_bullet_collisions(bullet, audio_system, boss_system);
        }

        const bool bullet_removed =
            registry.projectiles.size() < projectile_count_before ||
            !registry.projectiles.has(bullet);

        if (!bullet_removed) {
            ++i;
        }
    }
}
