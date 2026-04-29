//
// Created by zekai on 2026/2/7.
//

#include "hipshot_system.hpp"

#include "registry.hpp"
#include <cmath>

namespace {

    glm::vec2 compute_hipshot_spawn_position(const Motion& player_motion, glm::vec2 direction)
    {
        float len = glm::length(direction);
        if (len < 1e-3f) 
        {
            direction = { 1.f, 0.f };
        } else 
        {
            direction /= len;
        }

        const float facing = (std::abs(direction.x) > 0.05f)
            ? (direction.x >= 0.f ? 1.f : -1.f)
            : (player_motion.scale.x >= 0.f ? 1.f : -1.f);

        const float half_w = std::abs(player_motion.scale.x) * 0.5f;
        const float half_h = std::abs(player_motion.scale.y) * 0.5f;

        glm::vec2 hand_offset = 
        {
            facing * half_w * 0.72f,
            -half_h * 0.58f
        };

        glm::vec2 muzzle_forward = direction * 10.f;

        return player_motion.position + hand_offset + muzzle_forward;
    }

}

void hipshot_system::shoot() {

    if (registry.players.entities.empty()) {
        return;
    }

    Entity player = registry.players.entities[0];

    if (!registry.inputs.has(player) || !registry.motions.has(player) || !registry.damage.has(player)) {
        return;
    }

    auto& inputs = registry.inputs.get(player);
    auto& motion = registry.motions.get(player);
    auto& player_damage = registry.damage.get(player);

    TEXTURE_ASSET_ID projectile_texture = TEXTURE_ASSET_ID::PROJECTILE_1;
    CharacterType character_type = CharacterType::Prototype;
    if (registry.characterIdentities.has(player)) {
        character_type = registry.characterIdentities.get(player).type;
    }

    const bool yingxuan_sword = character_type == CharacterType::Yingxuan;
    const bool fence_bullet = character_type == CharacterType::Fence;
    if (yingxuan_sword) {
        projectile_texture = TEXTURE_ASSET_ID::PROJECTILE_SWORD;
    }

    // get shooting direction
    vec2 mouse_world = camera_pos + inputs.mouse_screen;

    vec2 initial_direction = mouse_world - motion.position;
    float initial_length = glm::length(initial_direction);
    if (initial_length  < 1e-3f) {
        return;
    }

    vec2 muzzle_pos = compute_hipshot_spawn_position(motion, initial_direction);

    vec2 direction = mouse_world - muzzle_pos;
    float length = glm::length(direction);

    if (length < 1e-3f) {
        return;
    }

    direction /= length;

    // Create Bullet
    Entity bullet = Entity();

    Motion bullet_motion;
    Damage bullet_damage;
    Projectile bullet_projectile;

    bullet_motion.position = muzzle_pos;
    bullet_motion.velocity = direction * BULLET_SPEED;
    if (yingxuan_sword) {
        bullet_motion.angle = atan2f(direction.y, direction.x) * 180.f / 3.14159265f;
        bullet_motion.scale = {44.f, 22.f};
    } else {
        bullet_motion.angle = 0.f;
        bullet_motion.scale = {20.f, 20.f};
    }
    bullet_damage.dmg = player_damage.dmg;

    registry.motions.emplace(bullet, bullet_motion);
    registry.damage.emplace(bullet, bullet_damage);

    bullet_projectile.damage = static_cast<int>(player_damage.dmg);
    bullet_projectile.hitbox = BULLET_RADIUS;

    registry.projectiles.emplace(bullet, bullet_projectile);

    if (yingxuan_sword || fence_bullet) {
        ProjectileTrailEmitter& trail = registry.projectileTrailEmitters.emplace(bullet);
        if (yingxuan_sword) {
            trail.color = vec3(0.30f, 0.70f, 1.00f);
            trail.spawn_interval_ms = 16.f;
            trail.particle_lifetime_ms = 360.f;
            trail.particle_scale_min = {5.f, 6.f};
            trail.particle_scale_max = {10.f, 12.f};
        } else {
            trail.color = vec3(1.00f, 0.26f, 0.22f);
            trail.spawn_interval_ms = 18.f;
            trail.particle_lifetime_ms = 300.f;
            trail.particle_scale_min = {4.f, 4.f};
            trail.particle_scale_max = {8.f, 8.f};
        }
    }

    DeathTimer bullet_death_timer;
    bullet_death_timer.timer = BULLET_LIFETIME;

    Hitbox bullet_hitbox;
    bullet_hitbox.size = bullet_motion.scale;

    registry.hitbox.emplace(bullet, bullet_hitbox);
    registry.deathTimer.emplace(bullet, bullet_death_timer);

    registry.renderRequests.insert(bullet, {
        projectile_texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });
}
