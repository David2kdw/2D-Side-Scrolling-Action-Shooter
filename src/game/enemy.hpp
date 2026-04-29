#pragma once
#include "engine/ecs/entity.hpp"
#include "engine/common/common.hpp"
#include "game/components.hpp"
#include "engine/common/player.hpp"

struct TileGrid;

// ============================================================================
// Enemy Interfaces
//
// Responsibilities:
// - This header defines the enemy-facing APIs used by other systems.
// - It does not perform aim/line-of-sight checks; callers must decide hits.
//
// Typical usage:
// - On aim hit, compute weakpoint hit and call enemy_on_aim_hit(...)
// - Each frame, call BulletHitSystem::step(...) and EnemyAISystem::step(...)
// ============================================================================

struct DamageSpec {
    float hp_damage = 0.f;
    float stagger_add = 0.f;
    bool enable_stagger = true;

    bool enable_hitstun = true;
    float hitstun_duration = 0.12f;

    bool hit_weakpoint = false;

    Entity source = Entity{};

    bool defer_death_until_knockback_end = false;
};

// Result of a damage application
// - applied: damage was processed
// - stunned: target entered stun state (stagger threshold reached)
struct DamageResult {
    bool applied = false;
    bool killed = false;
    bool stunned = false;
    float hp_after = 0.f;
    float stagger_after = 0.f;
};

struct EnemyVisuals {
    TEXTURE_ASSET_ID standing = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    TEXTURE_ASSET_ID running_first = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    int running_frames = 1;
    vec2 walk_scale = {38.4f, 112.6f};
    TEXTURE_ASSET_ID kneel = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    TEXTURE_ASSET_ID dead = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    TEXTURE_ASSET_ID stun_hit = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    TEXTURE_ASSET_ID stun_weak = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    vec2 dead_scale = {112.6f, 38.4f};
    float dead_y_shift_factor = 0.95f;
    vec2 stun_scale = {100.f, 100.f};
    vec2 stun_weak_scale = {38.4f * 1.4f, 112.6f};
};

const EnemyVisuals& get_enemy_visuals(EnemyType type);

struct EnemyMovementParams {
    float move_speed = 0.f;
    float jump_force = 0.f;
};

enum class EnemyHitPart {
    Body,
    Weakpoint,
    Head,
    LeftLeg,
    RightLeg
};

EnemyMovementParams get_enemy_movement_params(EnemyType type);

Entity create_enemy(vec2 position, EnemyType type);

DamageResult enemy_on_bullet_hit(Entity enemy, float damage, Entity source = Entity{});

// Precision hit: direct hit, caller must determine which zone was hit.
DamageResult enemy_on_aim_hit(Entity enemy, float damage, EnemyHitPart hit_part, Entity source = Entity{});
DamageResult enemy_on_aim_hit_ex(
    Entity enemy,
    float damage,
    EnemyHitPart hit_part,
    Entity source,
    bool allow_execution_stagger,
    bool allow_hitstun = true
);

void enemy_refresh_elite_weakpoints(Entity enemy);
void enemy_recover_from_kneel(Entity enemy);
bool enemy_can_be_executed(Entity enemy);

DamageResult enemy_apply_damage(Entity enemy, const DamageSpec& spec);

// Enemy attack
// Simple proximity attack with cooldown, uses Enemy::attack_range/contact_damage.
void enemy_try_attack_player(Entity enemy, Entity player);

void apply_player_hitstun(Entity player, float duration_ms);

bool player_is_invincible(Entity player);

void enemy_finalize_death(Entity enemy);

struct EnemyBulletSystem {
    void step(float elapsed_ms, Entity player);
};

// Very simple AI: move toward player, jump when a wall blocks the path
struct EnemyAISystem {
    void set_tile_grid(const TileGrid* grid) { tile_grid = grid; }
    void step(float elapsed_ms, Entity player);

private:
    const TileGrid* tile_grid = nullptr;
};
