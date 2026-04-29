#pragma once
#include "talisman_system.hpp"
#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "game/enemy.hpp"
#include "engine/audio/audio_system.hpp"
#include "game/destructible.hpp"
#include "game/boss_system.hpp"

class PrecisionShotSystem {
public:
    struct Config {
        float damage;

        TEXTURE_ASSET_ID hit_fx_texture = TEXTURE_ASSET_ID::HIT_EFFECT;
        TEXTURE_ASSET_ID hit_fx_texture_enemy = TEXTURE_ASSET_ID::HIT_EFFECT_PRECISION;
        TEXTURE_ASSET_ID hit_fx_texture_enemy_wp = TEXTURE_ASSET_ID::HIT_EFFECT_PRECISION_WEAKPOINT;
        vec2 hit_fx_scale = {40.f, 40.f};
        float hit_fx_lifetime_ms = 120.f;
        TEXTURE_ASSET_ID elite_weakpoint_marker_texture = TEXTURE_ASSET_ID::CROSSHAIR_GREEN;
        vec2 elite_weakpoint_marker_scale = {22.f, 22.f};
    };

    void init() { init(Config{}); }
    void init(Config cfg) { this->cfg = cfg; }

    void step(float elapsed_ms, Entity player, bool aiming, float cam_x, float cam_y, bool can_fire);

    void set_audio(AudioSystem* audio) { this->audio_system = audio; }
    void set_boss_system(BossSystem* boss) { this->boss_system = boss; }

private:
    Config cfg{};

    static bool point_in_aabb(vec2 p, vec2 center, vec2 size);
    static vec2 mouse_world(Entity player, float cam_x, float cam_y);

    bool pick_target_at_point(vec2 p, Entity& out_enemy, EnemyHitPart& out_hit_part) const;
    void update_elite_weakpoint_markers(bool aiming) const;

    void spawn_hit_fx(vec2 p) const;
    void spawn_hit_enemy_fx(vec2 p) const;
    void spawn_hit_enemy_wp_fx(vec2 p) const;

    static bool segment_aabb_first_hit(
        vec2 origin,
        vec2 end,
        vec2 box_center,
        vec2 box_size,
        float& out_t,
        vec2& out_hit_point
    );

    vec2 resolve_blocked_precision_point(Entity player, vec2 target_world) const;

    AudioSystem* audio_system = nullptr;
    BossSystem* boss_system = nullptr;

    bool pick_destructible_along_segment(vec2 origin, vec2 end, Entity& out_destructible, vec2& out_hit_point) const;

    void fire_pistol(Entity player, vec2 raw_target, vec2 resolved_target) const;
    void fire_shotgun(Entity player, vec2 raw_target, vec2 resolved_target) const;
    void fire_magnum(Entity player, vec2 raw_target, vec2 resolved_target) const;

    void fire_single_precision_hit(
        Entity player,
        vec2 raw_target,
        vec2 resolved_target,
        float damage,
        bool allow_execution_stagger
    ) const;

    void apply_weapon_knockback(
        Entity enemy,
        float dir,
        float speed,
        float duration_ms,
        float deceleration,
        bool kill_on_finish
    ) const;

    const talisman_system talisman_sys{};

    void try_apply_yingxuan_mark(
    Entity player,
    Entity enemy,
    EnemyHitPart hit_part,
    const DamageResult& damageResult
    ) const;

    struct BossPrecisionHit 
    {
        bool hit = false;
        bool is_core = false;
        Entity entity = Entity{};
        float t = 1e9f;
        vec2 hit_point = {0.f, 0.f};
    };

    bool pick_boss_target_along_segment(vec2 origin, vec2 end, BossPrecisionHit& out_hit) const;
};
