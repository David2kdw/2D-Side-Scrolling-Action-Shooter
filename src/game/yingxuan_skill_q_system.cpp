#include "game/yingxuan_skill_q_system.hpp"

#include <algorithm>
#include <iostream>
#include <random>

namespace {
constexpr int YINGXUAN_Q_TALISMAN_COST = 5;
constexpr int YINGXUAN_SWORD_RAIN_COUNT = 48;
constexpr float YINGXUAN_SWORD_RAIN_HEIGHT = 650.f;
constexpr float YINGXUAN_SWORD_RAIN_SPEED = 1250.f;
constexpr float YINGXUAN_SWORD_RAIN_LIFETIME_MS = 1200.f;
constexpr float YINGXUAN_SWORD_RAIN_DAMAGE = 75.f;
constexpr float YINGXUAN_SWORD_RAIN_HITBOX = 36.f;
constexpr vec2 YINGXUAN_SWORD_RAIN_SCALE = {32.f, 96.f};
constexpr float YINGXUAN_SWORD_RAIN_VIEW_MARGIN = 80.f;

std::mt19937& sword_rain_rng()
{
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
}

void yingxuan_skill_q_system::step(float elapsed_ms, Entity player)
{
    (void)elapsed_ms;

    if (!registry.players.has(player) || !registry.inputs.has(player) || !registry.skill_q.has(player))
        return;
    if (!registry.characterIdentities.has(player))
        return;
    if (registry.characterIdentities.get(player).type != CharacterType::Yingxuan)
        return;

    Input& input = registry.inputs.get(player);
    Skill_Q& skill = registry.skill_q.get(player);

    if (!input.key_Q_pressed)
        return;

    input.key_Q_pressed = false;

    if (skill.current_charge < skill.cast_cost) {
        std::cout << "Q skill not ready: "
                  << skill.current_charge << " / "
                  << skill.cast_cost << std::endl;
        return;
    }

    if (!talisman_sys.has_enough(player, YINGXUAN_Q_TALISMAN_COST)) {
        std::cout << "Q skill lacks talismans: "
                  << YINGXUAN_Q_TALISMAN_COST << " required" << std::endl;
        return;
    }

    if (!talisman_sys.consume(player, YINGXUAN_Q_TALISMAN_COST)) {
        return;
    }

    cast_sword_rain(player);
    skill.current_charge = 0.f;

    if (audio_system) {
        audio_system->play_sound("q_skill");
    }
}

void yingxuan_skill_q_system::cast_sword_rain(Entity player)
{
    if (!registry.motions.has(player))
        return;

    const vec2 center_pos = registry.motions.get(player).position;
    for (int i = 0; i < YINGXUAN_SWORD_RAIN_COUNT; ++i) {
        spawn_single_sword(player, center_pos);
    }
}

void yingxuan_skill_q_system::spawn_single_sword(Entity player, vec2 center_pos)
{
    (void)player;

    const float half_view_width = WINDOW_WIDTH_PX * 0.5f;
    std::uniform_real_distribution<float> x_dist(
        -half_view_width - YINGXUAN_SWORD_RAIN_VIEW_MARGIN,
        half_view_width + YINGXUAN_SWORD_RAIN_VIEW_MARGIN
    );
    std::uniform_real_distribution<float> y_jitter(0.f, 220.f);

    Entity sword = Entity();

    Motion& motion = registry.motions.emplace(sword);
    motion.position = {
        center_pos.x + x_dist(sword_rain_rng()),
        center_pos.y - YINGXUAN_SWORD_RAIN_HEIGHT - y_jitter(sword_rain_rng())
    };
    motion.velocity = {0.f, YINGXUAN_SWORD_RAIN_SPEED};
    motion.scale = YINGXUAN_SWORD_RAIN_SCALE;
    motion.angle = 90.f;

    Projectile& projectile = registry.projectiles.emplace(sword);
    projectile.damage = (int)YINGXUAN_SWORD_RAIN_DAMAGE;
    projectile.hitbox = YINGXUAN_SWORD_RAIN_HITBOX;

    Damage& damage = registry.damage.emplace(sword);
    damage.dmg = YINGXUAN_SWORD_RAIN_DAMAGE;

    Hitbox& hitbox = registry.hitbox.emplace(sword);
    hitbox.size = YINGXUAN_SWORD_RAIN_SCALE;

    SwordRainProjectile& sword_rain = registry.swordRainProjectiles.emplace(sword);
    sword_rain.damage = YINGXUAN_SWORD_RAIN_DAMAGE;

    ProjectileTrailEmitter& trail = registry.projectileTrailEmitters.emplace(sword);
    trail.color = vec3(0.30f, 0.72f, 1.00f);
    trail.spawn_interval_ms = 14.f;
    trail.particle_lifetime_ms = 340.f;
    trail.particle_scale_min = {5.f, 6.f};
    trail.particle_scale_max = {9.f, 12.f};

    DeathTimer& death_timer = registry.deathTimer.emplace(sword);
    death_timer.timer = YINGXUAN_SWORD_RAIN_LIFETIME_MS;

    registry.renderRequests.insert(sword, {
        TEXTURE_ASSET_ID::PROJECTILE_SWORD,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });
}
