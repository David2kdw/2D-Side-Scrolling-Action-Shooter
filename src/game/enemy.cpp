#include "game/enemy.hpp"
#include "game/components.hpp"
#include "game/physics_system.hpp"
#include "game/registry.hpp"
#include "game/item.hpp"
#include "game/tile_grid.hpp"
#include "game/astar_pathfinding.hpp"
#include "game/ai_helpers.hpp"
#include "game/decision_tree.hpp"
#include "game/yingxuan_skill_e_system.hpp"
#include "engine/render/render_types.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <glm/geometric.hpp>
#include <random>
#include <vector>

namespace {
void absorb_yingxuan_shield_damage(Entity player, float& damage) {
    if (damage <= 0.f) return;
    if (!registry.characterIdentities.has(player)) return;
    if (registry.characterIdentities.get(player).type != CharacterType::Yingxuan) return;

    YingxuanSkillESystem yingxuan_skill_e_system;
    yingxuan_skill_e_system.absorb_damage(player, damage);
}

struct EnemyConfig {
    EnemyType type = EnemyType::Basic;
    float max_hp = 100.f;
    vec2 scale = {38.4f, 112.6f};
    vec2 hitbox = {38.4f, 112.6f};
    vec2 dead_hitbox = {112.6f, 38.4f};
    float move_speed = 140.f;
    float jump_force = 550.f;
    float attack_cd = 2.f;
    float attack_range = 80.f;
    float melee_damage = 10.f;
    bool ranged = false;
    float preferred_range_min = 0.f;
    float preferred_range_max = 0.f;
    float projectile_speed = 0.f;
    float projectile_damage = 0.f;
    float projectile_ttl = 0.f;
    int clearance_tiles = 3;
    bool suppress_head_hitstun = false;
    float elite_leg_hp = 0.f;
    float elite_leg_damage_threshold = 0.f;
    float elite_execution_damage = 0.f;
    float elite_kneel_duration = 0.f;
    vec2 elite_kneeling_hitbox = {0.f, 0.f};
};

constexpr EnemyVisuals DEFAULT_VISUALS = {
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_STANDING,
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_RUNNING_1,
    5,
    {38.4f, 112.6f},
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_STANDING,
    TEXTURE_ASSET_ID::ENEMY_DEAD,
    TEXTURE_ASSET_ID::ENEMY_STUN_HIT,
    TEXTURE_ASSET_ID::ENEMY_STUN_WEAKPOINT,
    {112.6f, 38.4f},
    0.95f,
    {38.4f, 112.6f},
    {38.4f * 1.4f, 112.6f}
};

constexpr EnemyVisuals HEAVY_VISUALS = {
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_STANDING,
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_RUNNING_1,
    5,
    {68.4f, 112.6f},
    TEXTURE_ASSET_ID::ENEMY_PROTOTYPE_STANDING,
    TEXTURE_ASSET_ID::ENEMY_DEAD,
    TEXTURE_ASSET_ID::ENEMY_STUN_HIT,
    TEXTURE_ASSET_ID::ENEMY_STUN_WEAKPOINT,
    {112.6f, 68.4f},
    0.95f,
    {68.4f, 112.6f},
    {68.4f * 1.4f, 112.6f}
};

constexpr EnemyVisuals ELITE_VISUALS = {
    TEXTURE_ASSET_ID::ELITE_ENEMY_STANDING,
    TEXTURE_ASSET_ID::ELITE_ENEMY_WALKING_1,
    2,
    {128.f, 128.f},
    TEXTURE_ASSET_ID::ELITE_ENEMY_STUN,
    TEXTURE_ASSET_ID::ELITE_ENEMY_DEATH,
    TEXTURE_ASSET_ID::ELITE_ENEMY_STANDING,
    TEXTURE_ASSET_ID::ELITE_ENEMY_STANDING,
    {128.f, 128.f},
    0.9f,
    {128.f, 128.f},
    {70.f, 96.f}
};

constexpr std::array<EnemyVisuals, 4> ENEMY_VISUALS = {{
    // Basic
    DEFAULT_VISUALS,
    // Heavy
    HEAVY_VISUALS,
    // Ranged
    DEFAULT_VISUALS,
    // Elite
    ELITE_VISUALS
}};

constexpr std::array<EnemyConfig, 4> ENEMY_CONFIGS = {{
    // Basic melee
    { EnemyType::Basic, 100.f, {38.4f, 112.6f}, {38.4f, 112.6f}, {112.6f, 38.4f}, 150.f, 500.f, 2.0f, 50.f, 10.f, false, 40.f, 50.f, 0.f, 0.f, 0.f, 3, false, 0.f, 0.f, 0.f, 0.f, {0.f, 0.f} },
    // Heavy melee: slower but higher damage
    { EnemyType::Heavy, 160.f, {68.4f, 112.6f}, {68.4f, 112.6f}, {112.6f, 68.4f}, 80.f, 500.f, 2.5f, 50.f, 25.f, false, 40.f, 50.f, 0.f, 0.f, 0.f, 3, false, 0.f, 0.f, 0.f, 0.f, {0.f, 0.f} },
    { EnemyType::Ranged, 100.f, {38.4f, 112.6f}, {38.4f, 112.6f}, {112.6f, 38.4f}, 120.f, 500.f, 1.6f, 420.f, 5.f, true, 180.f, 320.f, 300.f, 12.f, 1.4f, 3, false, 0.f, 0.f, 0.f, 0.f, {0.f, 0.f} },
    { EnemyType::Elite, 450.f, {70.f, 128.f}, {70.f, 128.f}, {128.f, 70.f}, 90.f, 500.f, 2.4f, 70.f, 18.f, false, 40.f, 50.f, 0.f, 0.f, 0.f, 4, true, 40.f, 140.f, 200.f, 4.f, {70.f, 88.f} },
}};

const EnemyConfig& get_enemy_config(EnemyType type)
{
    for (const auto& cfg : ENEMY_CONFIGS) {
        if (cfg.type == type) return cfg;
    }
    return ENEMY_CONFIGS[0];
}

const EnemyVisuals& get_enemy_visuals_impl(EnemyType type)
{
    for (size_t i = 0; i < ENEMY_CONFIGS.size(); ++i) {
        if (ENEMY_CONFIGS[i].type == type) {
            return ENEMY_VISUALS[i];
        }
    }
    return ENEMY_VISUALS[0];
}

vec2 normalize(vec2 v)
{
    float len = glm::length(v);
    if (len < 0.0001f) return {1.f, 0.f};
    return v / len;
}

DecisionTree build_enemy_decision_tree()
{
    DecisionTree tree;
    tree.nodes.resize(9);

    tree.nodes[0].type = DecisionTree::DecisionNode::Type::Decision;
    tree.nodes[0].condition = [](const EnemyAIContext& ctx) { return ctx.in_vision; };
    tree.nodes[0].true_index = 1;
    tree.nodes[0].false_index = 4;

    tree.nodes[1].type = DecisionTree::DecisionNode::Type::Decision;
    tree.nodes[1].condition = [](const EnemyAIContext& ctx) { return ctx.should_retreat; };
    tree.nodes[1].true_index = 8;
    tree.nodes[1].false_index = 2;

    tree.nodes[2].type = DecisionTree::DecisionNode::Type::Decision;
    tree.nodes[2].condition = [](const EnemyAIContext& ctx) { return ctx.can_attack; };
    tree.nodes[2].true_index = 7;
    tree.nodes[2].false_index = 3;

    tree.nodes[3].type = DecisionTree::DecisionNode::Type::Action;
    tree.nodes[3].action = EnemyActionId::Chase;

    tree.nodes[4].type = DecisionTree::DecisionNode::Type::Decision;
    tree.nodes[4].condition = [](const EnemyAIContext& ctx) { return ctx.has_last_seen; };
    tree.nodes[4].true_index = 5;
    tree.nodes[4].false_index = 6;

    tree.nodes[5].type = DecisionTree::DecisionNode::Type::Action;
    tree.nodes[5].action = EnemyActionId::ChaseLastSeen;

    tree.nodes[6].type = DecisionTree::DecisionNode::Type::Action;
    tree.nodes[6].action = EnemyActionId::Patrol;

    tree.nodes[7].type = DecisionTree::DecisionNode::Type::Action;
    tree.nodes[7].action = EnemyActionId::Attack;

    tree.nodes[8].type = DecisionTree::DecisionNode::Type::Action;
    tree.nodes[8].action = EnemyActionId::Retreat;

    tree.root_index = 0;
    return tree;
}

DecisionTree& enemy_decision_tree()
{
    static DecisionTree tree = build_enemy_decision_tree();
    return tree;
}


bool enemy_step_tile(const Motion& motion, const Hitbox& hitbox, int& out_c, int& out_r)
{
    const float tile = PLATFORM_TILE_SIZE;
    if (tile <= 0.f) return false;
    vec2 feet = {motion.position.x, motion.position.y + hitbox.size.y * 0.5f - 1.f};
    out_c = (int)std::floor(feet.x / tile);
    out_r = (int)std::floor(feet.y / tile);
    return true;
}

bool apply_path_movement(Entity e, Motion& em, Enemy& enemy, float& out_desired)
{
    if (!registry.enemyPaths.has(e) || !registry.hitbox.has(e)) return false;
    EnemyPathState& state = registry.enemyPaths.get(e);
    if (!state.path.success || state.path.steps.empty()) return false;

    bool on_ground = is_on_ground(e);
    bool at_step_tile = false;
    if (on_ground) {
        int cur_c = 0;
        int cur_r = 0;
        if (enemy_step_tile(em, registry.hitbox.get(e), cur_c, cur_r)) {
            if (state.index < (int)state.path.steps.size()) {
                const PathStep& step = state.path.steps[state.index];
                if (cur_c == step.c && cur_r == step.r) {
                    at_step_tile = true;
                    if (state.index + 1 < (int)state.path.steps.size()) {
                        const PathStep& next = state.path.steps[state.index + 1];
                        if (cur_c == next.c && cur_r == next.r) {
                            state.index++;
                            at_step_tile = false;
                        }
                    }
                } else {
                    for (int i = 0; i < (int)state.path.steps.size(); ++i) {
                        if (state.path.steps[i].c == cur_c && state.path.steps[i].r == cur_r) {
                            state.index = i;
                            at_step_tile = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    if (state.index >= (int)state.path.steps.size()) return false;
    if (state.index + 1 >= (int)state.path.steps.size()) return false;

    const PathStep& step = state.path.steps[state.index];
    const PathStep& next = state.path.steps[state.index + 1];
    const float target_x = (next.c + 0.5f) * PLATFORM_TILE_SIZE;
    float dx = target_x - em.position.x;

    if (on_ground && step.action == PathAction::Jump) {
        const float snap_range = PLATFORM_TILE_SIZE * 0.45f;
        if (std::abs(dx) <= snap_range) {
            state.index++;
            at_step_tile = false;
        }
    }

    if (step.action == PathAction::Jump && on_ground && at_step_tile) {
        int dc = std::abs(next.c - step.c);
        if (dc <= 1) {
            em.velocity.y = -em.jump_force;
            state.jump_in_progress = true;
            state.landing_c = next.c;
            state.last_move_dir = (next.c >= step.c) ? 1.f : -1.f;
        } else {
            int jump_dir = (next.c >= step.c) ? 1 : -1;
            float edge_threshold = 0.73f;
            if (jump_dir < 0) {
                edge_threshold = 0.27f;
            }
            float edge_x = (step.c + edge_threshold) * PLATFORM_TILE_SIZE;
            bool at_edge = (jump_dir > 0) ? (em.position.x >= edge_x) : (em.position.x <= edge_x);
            if (at_edge) {
                em.velocity.y = -em.jump_force;
                state.jump_in_progress = true;
                state.landing_c = next.c;
                state.last_move_dir = (float)jump_dir;
            }
        }
    }

    // If a jump was initiated, lock movement after landing until reaching landing tile center
    if (step.action == PathAction::Jump && state.jump_in_progress && on_ground) {
        state.jump_in_progress = false;
        state.landing_lock = true;
    }

    const float dead_zone = 4.f;
    if (std::abs(dx) <= dead_zone) {
        out_desired = 0.f;
    } else {
        out_desired = (dx >= 0.f) ? 1.f : -1.f;
    }

    if (state.landing_lock) {
        float landing_target_x = (state.landing_c + 0.5f) * PLATFORM_TILE_SIZE;
        float landing_dx = landing_target_x - em.position.x;
        if (std::abs(landing_dx) <= dead_zone) {
            state.landing_lock = false;
            if (state.index + 1 < (int)state.path.steps.size() &&
                state.path.steps[state.index + 1].c == state.landing_c) {
                state.index++;
            }
        } else {
            out_desired = (landing_dx >= 0.f) ? 1.f : -1.f;
        }
    }

    // Lock horizontal direction while airborne
    if (!on_ground && state.last_move_dir != 0.f) {
        out_desired = state.last_move_dir;
    }
    if (on_ground) {
        state.last_move_dir = out_desired;
    }

    if (!on_ground && state.last_move_dir == 0.f) {
        state.last_move_dir = (next.c >= step.c) ? 1.f : -1.f;
        out_desired = state.last_move_dir;
    }

    (void)enemy;
    return true;
}

void add_default_drops(Dropable& dropable, EnemyType type)
{
    // change if different distribution needed
    (void)type;
    dropable.item_to_weight.emplace(Item{ItemId::Pill, 1}, 1.f);
    dropable.item_to_weight.emplace(Item{ItemId::Gold, 20}, 1.f);
    dropable.item_to_weight.emplace(Item{ItemId::Gold, 30}, 1.f);
    dropable.item_to_weight.emplace(Item{ItemId::Ammo, 20}, 1.f);

    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_1, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_2, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_3, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_4, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_5, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_6, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_7, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_8, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_9, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_10, 1}, 0.1f);
}

bool pick_weighted_item(const Dropable& dropable, Item& out_item)
{
    if (dropable.item_to_weight.empty()) return false;

    float total = 0.f;
    for (const auto& kv : dropable.item_to_weight) {
        total += std::max(0.f, kv.second);
    }
    if (total <= 0.f) return false;

    static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(0.f, total);
    float pick = dist(rng);

    float acc = 0.f;
    for (const auto& kv : dropable.item_to_weight) {
        acc += std::max(0.f, kv.second);
        if (pick <= acc) {
            out_item = kv.first;
            return true;
        }
    }

    out_item = dropable.item_to_weight.begin()->first;
    return true;
}

void set_elite_kneeling_layout(Entity enemy, const EnemyConfig& cfg, EliteEnemyState& elite_state, EliteWeakpoints& weakpoints)
{
    elite_state.kneeling = true;
    elite_state.execution_window_open = true;

    weakpoints.head.offset = {0.f, -cfg.elite_kneeling_hitbox.y * 0.2f};
    weakpoints.head.size = {cfg.elite_kneeling_hitbox.x * 0.45f, cfg.elite_kneeling_hitbox.y * 0.22f};
    weakpoints.left_leg.offset = {-cfg.elite_kneeling_hitbox.x * 0.24f, cfg.elite_kneeling_hitbox.y * 0.1f};
    weakpoints.left_leg.size = {cfg.elite_kneeling_hitbox.x * 0.3f, cfg.elite_kneeling_hitbox.y * 0.28f};
    weakpoints.right_leg.offset = {cfg.elite_kneeling_hitbox.x * 0.24f, cfg.elite_kneeling_hitbox.y * 0.1f};
    weakpoints.right_leg.size = {cfg.elite_kneeling_hitbox.x * 0.3f, cfg.elite_kneeling_hitbox.y * 0.28f};

    if (registry.hitbox.has(enemy)) {
        registry.hitbox.get(enemy).size = cfg.elite_kneeling_hitbox;
    }
}

void set_elite_standing_layout(Entity enemy, const EnemyConfig& cfg, EliteEnemyState& elite_state, EliteWeakpoints& weakpoints)
{
    elite_state.kneeling = false;
    elite_state.execution_window_open = false;

    weakpoints.head.offset = {0.f, -cfg.hitbox.y * 0.35f};
    weakpoints.head.size = {cfg.hitbox.x * 0.45f, cfg.hitbox.y * 0.2f};
    weakpoints.left_leg.offset = {-cfg.hitbox.x * 0.22f, cfg.hitbox.y * 0.28f};
    weakpoints.left_leg.size = {cfg.hitbox.x * 0.28f, cfg.hitbox.y * 0.38f};
    weakpoints.right_leg.offset = {cfg.hitbox.x * 0.22f, cfg.hitbox.y * 0.28f};
    weakpoints.right_leg.size = {cfg.hitbox.x * 0.28f, cfg.hitbox.y * 0.38f};

    if (registry.hitbox.has(enemy)) {
        registry.hitbox.get(enemy).size = cfg.hitbox;
    }
}

void reset_elite_leg_health(EliteWeakpoints& weakpoints)
{
    weakpoints.left_leg.hp = weakpoints.left_leg.max_hp;
    weakpoints.right_leg.hp = weakpoints.right_leg.max_hp;
    weakpoints.accumulated_leg_damage = 0.f;
    weakpoints.left_leg.enabled = true;
    weakpoints.right_leg.enabled = true;
}

Entity create_enemy_bullet(vec2 position, vec2 direction, const EnemyConfig& cfg)
{
    Entity b = Entity();

    Motion& motion = registry.motions.emplace(b);
    Hitbox& hitbox = registry.hitbox.emplace(b);
    Damage& damage = registry.damage.emplace(b);
    EnemyBullet& bullet = registry.enemyBullets.emplace(b);

    motion.position = position;
    motion.velocity = normalize(direction) * cfg.projectile_speed;
    motion.scale = vec2(16.f, 16.f);

    hitbox.size = vec2(16.f, 16.f);
    damage.dmg = cfg.projectile_damage;
    bullet.ttl = cfg.projectile_ttl;

    registry.renderRequests.insert(b, {
        TEXTURE_ASSET_ID::PROJECTILE_1,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    return b;
}
}

const EnemyVisuals& get_enemy_visuals(EnemyType type)
{
    return get_enemy_visuals_impl(type);
}

EnemyMovementParams get_enemy_movement_params(EnemyType type)
{
    const EnemyConfig& cfg = get_enemy_config(type);
    EnemyMovementParams params{};
    params.move_speed = cfg.move_speed;
    params.jump_force = cfg.jump_force;
    return params;
}

void enemy_refresh_elite_weakpoints(Entity enemy)
{
    if (!registry.enemies.has(enemy) || !registry.eliteEnemyStates.has(enemy) || !registry.eliteWeakpoints.has(enemy)) {
        return;
    }

    const Enemy& enemy_comp = registry.enemies.get(enemy);
    const EnemyConfig& cfg = get_enemy_config(enemy_comp.type);
    EliteEnemyState& elite_state = registry.eliteEnemyStates.get(enemy);
    EliteWeakpoints& weakpoints = registry.eliteWeakpoints.get(enemy);

    if (elite_state.kneeling) {
        set_elite_kneeling_layout(enemy, cfg, elite_state, weakpoints);
    } else {
        set_elite_standing_layout(enemy, cfg, elite_state, weakpoints);
    }
}

void enemy_recover_from_kneel(Entity enemy)
{
    if (!registry.enemies.has(enemy) || !registry.eliteEnemyStates.has(enemy) || !registry.eliteWeakpoints.has(enemy)) {
        return;
    }

    Enemy& enemy_comp = registry.enemies.get(enemy);
    EliteEnemyState& elite_state = registry.eliteEnemyStates.get(enemy);
    EliteWeakpoints& weakpoints = registry.eliteWeakpoints.get(enemy);

    reset_elite_leg_health(weakpoints);
    set_elite_standing_layout(enemy, get_enemy_config(enemy_comp.type), elite_state, weakpoints);
    elite_state.reset_legs_on_recover = false;
    enemy_comp.state = EnemyState::Idle;

    if (registry.staggers.has(enemy)) {
        Stagger& st = registry.staggers.get(enemy);
        st.in_stagger_stun = false;
        st.stunned_time = 0.f;
    }
}

bool enemy_can_be_executed(Entity enemy)
{
    if (!registry.enemies.has(enemy)) return false;
    const Enemy& enemy_comp = registry.enemies.get(enemy);
    if (enemy_comp.state != EnemyState::Stunned) return false;

    if (registry.eliteEnemyStates.has(enemy)) {
        const EliteEnemyState& elite_state = registry.eliteEnemyStates.get(enemy);
        return elite_state.kneeling && elite_state.execution_window_open;
    }

    return registry.staggers.has(enemy) && registry.staggers.get(enemy).in_stagger_stun;
}

Entity create_enemy(vec2 position, EnemyType type)
{
    Entity e = Entity();

    Enemy &enemy = registry.enemies.emplace(e);
    Motion &motion = registry.motions.emplace(e);
    Hitbox &hitbox = registry.hitbox.emplace(e);
    PolygonHitbox& poly = registry.polygonHitboxes.emplace(e);
    Health &health = registry.health.emplace(e);
    Physics &physics = registry.physics.emplace(e);
    Dropable &dropable = registry.dropable.emplace(e);

    const EnemyConfig& cfg = get_enemy_config(type);
    const EnemyVisuals& visuals = get_enemy_visuals(type);

    enemy.type = type;
    enemy.clearance_tiles = cfg.clearance_tiles;
    enemy.ignores_head_hitstun = cfg.suppress_head_hitstun;
    motion.position = position;
    motion.scale = visuals.walk_scale;
    motion.move_speed = cfg.move_speed;
    motion.jump_force = cfg.jump_force;
    hitbox.size = cfg.hitbox;
    health.hp = cfg.max_hp;
    physics.gravity = GRAVITY;

    switch (type) 
    {
    case EnemyType::Basic:
        poly.local_points = {
            {-18.f, -36.f},
            { 18.f, -36.f},
            { 28.f,  -8.f},
            { 20.f,  34.f},
            {-20.f,  34.f},
            {-28.f,  -8.f}
        };
        break;

    case EnemyType::Heavy:
        poly.local_points = {
            {-24.f, -42.f},
            { 24.f, -42.f},
            { 34.f, -10.f},
            { 28.f,  40.f},
            {-28.f,  40.f},
            {-34.f, -10.f}
        };
        break;

    case EnemyType::Ranged:
        poly.local_points = {
            {-16.f, -34.f},
            { 16.f, -34.f},
            { 24.f,  -8.f},
            { 18.f,  32.f},
            {-18.f,  32.f},
            {-24.f,  -8.f}
        };
        break;

    case EnemyType::Elite:
        poly.local_points = {
            {-32.f, -58.f},
            { 32.f, -58.f},
            { 38.f, -18.f},
            { 35.f,  58.f},
            {-35.f,  58.f},
            {-38.f, -18.f}
        };
        break;
    }

    poly.offset = {0.f, 20.f};
    poly.enabled = true;

    enemy.attack_cd = cfg.attack_cd;
    enemy.attack_range = cfg.attack_range;
    enemy.contact_damage = cfg.melee_damage;
    add_default_drops(dropable, type);

    registry.staggers.emplace(e);
    if (type == EnemyType::Elite) {
        EliteEnemyState& elite_state = registry.eliteEnemyStates.emplace(e);
        elite_state.kneel_duration = cfg.elite_kneel_duration;
        elite_state.execution_damage = cfg.elite_execution_damage;
        elite_state.standing_hitbox = cfg.hitbox;
        elite_state.kneeling_hitbox = cfg.elite_kneeling_hitbox;

        EliteWeakpoints& weakpoints = registry.eliteWeakpoints.emplace(e);
        weakpoints.head.kind = EnemyWeakpointKind::Head;
        weakpoints.head.enabled = true;

        weakpoints.left_leg.kind = EnemyWeakpointKind::LeftLeg;
        weakpoints.left_leg.max_hp = cfg.elite_leg_hp;
        weakpoints.left_leg.hp = cfg.elite_leg_hp;
        weakpoints.left_leg.enabled = true;
        weakpoints.left_leg.show_marker = true;

        weakpoints.right_leg.kind = EnemyWeakpointKind::RightLeg;
        weakpoints.right_leg.max_hp = cfg.elite_leg_hp;
        weakpoints.right_leg.hp = cfg.elite_leg_hp;
        weakpoints.right_leg.enabled = true;
        weakpoints.right_leg.show_marker = true;

        weakpoints.leg_damage_threshold = cfg.elite_leg_damage_threshold;
        registry.eliteWeakpointMarkers.emplace(e);
        enemy_refresh_elite_weakpoints(e);
    } else {
        // Default weakpoint: upper third of the body
        Weakpoint &wp = registry.weakpoints.emplace(e);
        wp.size = vec2(hitbox.size.x * 0.9f, hitbox.size.y / 5.f);
        wp.offset = vec2(0.f, -hitbox.size.y * 0.5f + wp.size.y * 0.5f);
    }

    registry.renderRequests.insert(e, {
        visuals.standing,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    SpriteAnimation& anim = registry.spriteAnimations.emplace(e);
    anim.frame = 0;
    anim.frame_count = visuals.running_frames;
    anim.base_fps = 6.f;
    anim.max_fps  = 14.f;
    anim.speed_for_max_fps = motion.move_speed;
    if (type == EnemyType::Elite)
    {
        anim.base_fps = 3.f;
        anim.max_fps  = 6.f;
        anim.speed_for_max_fps = motion.move_speed * 1.5;
    }

    anim.timer_ms = 0.f;
    anim.first_texture = visuals.running_first;
    anim.playing = false;

    return e;
}

DamageResult enemy_apply_damage(Entity enemy, const DamageSpec& spec)
{
    DamageResult result{};

    if (!registry.enemies.has(enemy) || !registry.health.has(enemy)) {
        return result;
    }

    Enemy &e = registry.enemies.get(enemy);
    Health &health = registry.health.get(enemy);

    if (e.state == EnemyState::Dead) return result;

    health.hp -= spec.hp_damage;
    result.applied = true;

    if (health.hp <= 0.f) {
        result.killed = true;
        result.hp_after = 0.f;
        health.hp = 0.f;

        if (spec.defer_death_until_knockback_end) 
        {
            e.state = EnemyState::Stunned;

            if (registry.motions.has(enemy)) {
                registry.motions.get(enemy).velocity = vec2(0.f);
            }

            return result;
        }

        enemy_finalize_death(enemy);
        
        return result;

    }

    if (spec.enable_hitstun && registry.staggers.has(enemy)) {
        Stagger &st = registry.staggers.get(enemy);

        st.stunned_time = std::max(st.stunned_time, spec.hitstun_duration);

        e.state = EnemyState::Stunned;

        // Freeze movement during hit-stun
        if (registry.motions.has(enemy)) {
            registry.motions.get(enemy).velocity = vec2(0.f);
        }
    }

    Stagger &stagger = registry.staggers.get(enemy);
    if (spec.enable_stagger && registry.staggers.has(enemy) && !stagger.in_stagger_stun) {
        stagger.meter += spec.stagger_add;
        if (stagger.meter >= stagger.threshold ) {
            stagger.meter = 0.f;
            stagger.stunned_time = stagger.stunned_duration;
            stagger.in_stagger_stun = true;

            result.stunned = true;
            e.state = EnemyState::Stunned;

            // Freeze movement during stagger stun
            if (registry.motions.has(enemy)) 
            {
                registry.motions.get(enemy).velocity = vec2(0.f);
            }
        }
        result.stagger_after = stagger.meter;
    }

    // Freeze movement during execution
    if (registry.executionLaunched.has(enemy))
    {
        registry.motions.get(enemy).velocity = vec2(0.f);
    }

    result.hp_after = health.hp;
    return result;
}

DamageResult enemy_on_bullet_hit(Entity enemy, float damage, Entity source)
{
    DamageSpec spec{};
    spec.hp_damage = damage;
    spec.enable_stagger = false;
    spec.source = source;

    if (registry.enemies.has(enemy) && registry.enemies.get(enemy).type == EnemyType::Elite) {
        spec.enable_hitstun = false;
    }

    return enemy_apply_damage(enemy, spec);
}

DamageResult enemy_on_aim_hit(Entity enemy, float damage, EnemyHitPart hit_part, Entity source)
{
    return enemy_on_aim_hit_ex(enemy, damage, hit_part, source, true);
}

DamageResult enemy_on_aim_hit_ex(
    Entity enemy,
    float damage,
    EnemyHitPart hit_part,
    Entity source,
    bool allow_execution_stagger,
    bool allow_hitstun
)
{
    DamageSpec spec{};
    spec.hp_damage = damage;
    spec.enable_stagger = allow_execution_stagger;
    spec.enable_hitstun = allow_hitstun;
    spec.source = source;

    if (registry.eliteWeakpoints.has(enemy) && registry.eliteEnemyStates.has(enemy)) {
        spec.enable_hitstun = false;
        spec.enable_stagger = false;
        spec.stagger_add = 0.f;

        DamageResult result = enemy_apply_damage(enemy, spec);
        if (!result.applied || result.killed) {
            return result;
        }

        EliteWeakpoints& elite = registry.eliteWeakpoints.get(enemy);
        EliteEnemyState& elite_state = registry.eliteEnemyStates.get(enemy);

        if ((hit_part == EnemyHitPart::LeftLeg || hit_part == EnemyHitPart::RightLeg) && !elite_state.kneeling) {
            EnemyWeakpointZone& leg = (hit_part == EnemyHitPart::LeftLeg) ? elite.left_leg : elite.right_leg;
            if (leg.hp > 0.f) {
                leg.hp = std::max(0.f, leg.hp - damage);
                elite.accumulated_leg_damage += damage;
                if (leg.hp <= 0.f) {
                    leg.enabled = false;
                }
            }

            if (elite.left_leg.hp <= 0.f && elite.right_leg.hp <= 0.f) {
                Enemy& enemy_comp = registry.enemies.get(enemy);
                enemy_comp.state = EnemyState::Stunned;
                elite_state.kneel_duration = std::max(elite_state.kneel_duration, get_enemy_config(enemy_comp.type).elite_kneel_duration);
                if (registry.staggers.has(enemy)) {
                    Stagger& st = registry.staggers.get(enemy);
                    st.in_stagger_stun = false;
                    st.stunned_time = elite_state.kneel_duration;
                }
                set_elite_kneeling_layout(enemy, get_enemy_config(enemy_comp.type), elite_state, elite);
                if (registry.motions.has(enemy)) {
                    registry.motions.get(enemy).velocity = vec2(0.f);
                }
                result.stunned = true;
            }
        }

        result.hp_after = registry.health.has(enemy) ? registry.health.get(enemy).hp : result.hp_after;
        return result;
    }

    if (allow_execution_stagger && hit_part == EnemyHitPart::Weakpoint && registry.weakpoints.has(enemy)) {
        const Weakpoint& wp = registry.weakpoints.get(enemy);
        spec.stagger_add = wp.stagger_bonus;
    } else {
        spec.stagger_add = 0.f;
    }

    return enemy_apply_damage(enemy, spec);
}

void enemy_try_attack_player(Entity enemy, Entity player)
{
    if (!registry.enemies.has(enemy) || !registry.motions.has(enemy)) return;
    if (!registry.motions.has(player)) return;

    Enemy &e = registry.enemies.get(enemy);
    if (e.state == EnemyState::Dead || e.state == EnemyState::Stunned) return;

    if (e.attack_cd_timer > 0.f) return;

    Motion &em = registry.motions.get(enemy);
    Motion &pm = registry.motions.get(player);

    float dist = length(pm.position - em.position);
    if (dist > e.attack_range) return;

    if (registry.health.has(player) && !player_is_invincible(player)) 
    {
        float damage = e.contact_damage;
        absorb_yingxuan_shield_damage(player, damage);

        Health &hp = registry.health.get(player);
        if (damage > 0.f) {
            hp.hp = std::max(0.f, hp.hp - damage);
            apply_player_hitstun(player, 180.f);
        }
    }

    e.attack_cd_timer = e.attack_cd;
}



void EnemyBulletSystem::step(float elapsed_ms, Entity player)
{
    float dt = elapsed_ms / 1000.f;

    bool has_player = registry.motions.has(player) && registry.hitbox.has(player);
    Motion* pm = has_player ? &registry.motions.get(player) : nullptr;
    Hitbox* ph = has_player ? &registry.hitbox.get(player) : nullptr;

    std::vector<Entity> to_remove;

    for (Entity bullet : registry.enemyBullets.entities) {
        if (!registry.enemyBullets.has(bullet)) continue;
        if (!registry.motions.has(bullet) || !registry.hitbox.has(bullet)) continue;

        EnemyBullet& eb = registry.enemyBullets.get(bullet);
        Motion& bm = registry.motions.get(bullet);
        Hitbox& bh = registry.hitbox.get(bullet);

        eb.ttl -= dt;
        if (eb.ttl <= 0.f) {
            to_remove.push_back(bullet);
            continue;
        }

        bm.position += bm.velocity * dt;

        bool hit = false;
        if (has_player && aabb_overlap(bm.position, bh.size, pm->position, ph->size)) {
            bool invincible = player_is_invincible(player);

            if (!invincible) {
                if (registry.health.has(player) && registry.damage.has(bullet)) {
                    float damage = registry.damage.get(bullet).dmg;
                    absorb_yingxuan_shield_damage(player, damage);

                    Health& hp = registry.health.get(player);
                    if (damage > 0.f) {
                        hp.hp = std::max(0.f, hp.hp - damage);
                        apply_player_hitstun(player, 200.f);
                    }
                }
                hit = true;
            }
        }

        if (!hit) {
            for (Entity plat_e : registry.platforms.entities) {
                if (!registry.hitbox.has(plat_e) || !registry.motions.has(plat_e)) continue;
                Hitbox& plat_col = registry.hitbox.get(plat_e);
                Motion& plat_motion = registry.motions.get(plat_e);
                if (aabb_overlap(bm.position, bh.size, plat_motion.position, plat_col.size)) {
                    hit = true;
                    break;
                }
            }
        }

        if (hit) {
            to_remove.push_back(bullet);
        }
    }

    for (Entity e : to_remove) {
        registry.remove_all_components_of(e);
    }
}

bool player_is_invincible(Entity player)
{
    if (registry.playerExecutions.has(player))
    {
        const PlayerExecution& pe = registry.playerExecutions.get(player);
        if (pe.active)
            return true;
    }

    if (!registry.dodges.has(player)) 
        return false;

    Dodge& dodge = registry.dodges.get(player);
    if (!dodge.active) 
        return false;

    float elapsed_in_dodge = dodge.duration_ms - dodge.timer_ms;
    return elapsed_in_dodge <= dodge.invincible_ms;
}

static void enemy_try_ranged_attack(Entity enemy, Entity player, const EnemyConfig& cfg)
{
    if (!registry.enemies.has(enemy) || !registry.motions.has(enemy)) return;
    if (!registry.motions.has(player)) return;

    Enemy& e = registry.enemies.get(enemy);
    if (e.state == EnemyState::Dead || e.state == EnemyState::Stunned) return;
    if (e.attack_cd_timer > 0.f) return;

    Motion& em = registry.motions.get(enemy);
    Motion& pm = registry.motions.get(player);

    vec2 to_player = pm.position - em.position;
    float dist = glm::length(to_player);
    if (dist > e.attack_range) return;

    vec2 bullet_pos = em.position + normalize(to_player) * 24.f;
    bullet_pos.y -= 20.f;
    create_enemy_bullet(bullet_pos, to_player, cfg);

    e.attack_cd_timer = e.attack_cd;
}

void apply_player_hitstun(Entity player, float duration_ms = 180.f)
{
    if (!registry.motions.has(player) || !registry.renderRequests.has(player))
        return;

    Motion& pm = registry.motions.get(player);
    RenderRequest& rr = registry.renderRequests.get(player);

    if (!registry.hitstuns.has(player)) {
        Hitstun& hs = registry.hitstuns.emplace(player);
        hs.duration_ms = duration_ms;
        hs.timer_ms = duration_ms;
        hs.previous_tex = rr.used_texture;
        hs.freeze_motion = true;
    } else {
        Hitstun& hs = registry.hitstuns.get(player);
        hs.duration_ms = std::max(hs.duration_ms, duration_ms);
        hs.timer_ms = std::max(hs.timer_ms, duration_ms);
    }

    CharacterType ctype = CharacterType::Prototype;
    if (registry.characterIdentities.has(player))
        ctype = registry.characterIdentities.get(player).type;
    rr.used_texture = get_character_texture(ctype, CharacterAnimState::Attacked, 0);

    pm.velocity.x = 0.f;
}

void EnemyAISystem::step(float elapsed_ms, Entity player)
{
    float dt = elapsed_ms / 1000.f;
    if (!registry.motions.has(player)) return;

    Motion &pm = registry.motions.get(player);
    
    for (Entity e : registry.enemies.entities) {
        if (!registry.enemies.has(e) || !registry.motions.has(e)) continue;

        Enemy &enemy = registry.enemies.get(e);
        Motion &em = registry.motions.get(e);

        if (enemy.state == EnemyState::Dead) continue;

        enemy_refresh_elite_weakpoints(e);

        if (registry.executionKnockbacks.has(e))
        {
            auto& kb = registry.executionKnockbacks.get(e);

            kb.ms_remaining -= elapsed_ms;

            em.velocity.x = kb.velocity_x;

            float dv = kb.deceleration * dt;
            if (kb.velocity_x > 0.f) 
            {
                kb.velocity_x = std::max(0.f, kb.velocity_x - dv);
            } 
            else if (kb.velocity_x < 0.f) 
            {
                kb.velocity_x = std::min(0.f, kb.velocity_x + dv);
            }

            if (kb.ms_remaining <= 0.f || std::abs(kb.velocity_x) < 5.f)
            {
                bool should_die_now = kb.kill_on_finish;

                em.velocity.x = 0.f;
                registry.executionKnockbacks.remove(e);

                if (should_die_now)
                {
                    enemy_finalize_death(e);
                }
                else if (enemy.state != EnemyState::Dead)
                {
                    enemy.state = EnemyState::Idle;

                    if (registry.staggers.has(e))
                    {
                        auto& st = registry.staggers.get(e);
                        st.in_stagger_stun = false;
                        st.stunned_time = 0.f;
                    }
                }
            }

            continue;
        }

        if (registry.executionLaunched.has(e)) 
        {
            em.velocity.x = 0.f;
            continue;
        }

        if (enemy.state == EnemyState::Stunned && registry.staggers.has(e)) {
            Stagger& st = registry.staggers.get(e);
            st.stunned_time = std::max(0.f, st.stunned_time - dt);
            if (registry.eliteEnemyStates.has(e)) {
                EliteEnemyState& elite_state = registry.eliteEnemyStates.get(e);
                em.velocity = {0.f, em.velocity.y};
                if (st.stunned_time <= 0.f && elite_state.kneeling) {
                    enemy_recover_from_kneel(e);
                }
            } else if (st.stunned_time <= 0.f) {
                enemy.state = EnemyState::Idle;
                st.in_stagger_stun = false;

                const EnemyVisuals& visuals = get_enemy_visuals(enemy.type);
                float dir =  (em.scale.x >= 0.f) ? 1.f : -1.f;
                em.scale.x = visuals.stun_scale.x * dir;
                em.scale.y = visuals.stun_scale.y;
            }
            continue;
        }

    
        if (enemy.attack_cd_timer > 0.f) {
            enemy.attack_cd_timer = std::max(0.f, enemy.attack_cd_timer - dt);
        }

        const EnemyConfig& cfg = get_enemy_config(enemy.type);

        vec2 to_player = pm.position - em.position;
        float dist = glm::length(to_player);
        float facing = (em.scale.x >= 0.f) ? 1.f : -1.f;
        float tile = (tile_grid && tile_grid->tile_size > 0.f) ? tile_grid->tile_size : PLATFORM_TILE_SIZE;
        float vision_w = 13.f * tile;
        float vision_h = 8.f * tile;
        float vision_dir = (std::abs(to_player.x) <= vision_w) ? ((to_player.x >= 0.f) ? 1.f : -1.f) : facing;
        float forward = vision_w * 0.7f;
        float back = vision_w * 0.3f;
        float min_x = (vision_dir >= 0.f) ? (em.position.x - back) : (em.position.x - forward);
        float max_x = (vision_dir >= 0.f) ? (em.position.x + forward) : (em.position.x + back);
        float min_y = em.position.y - vision_h * 0.5f;
        float max_y = em.position.y + vision_h * 0.5f;

        bool in_vision = point_in_rect(pm.position, min_x, max_x, min_y, max_y);
        bool los = in_vision ? has_line_of_sight(em.position, pm.position) : false;

        float desired = 0.f;
        bool used_path = false;
        bool patrol_jump = false;

        EnemyAIContext ctx{};
        ctx.in_vision = in_vision;
        ctx.has_los = los;
        ctx.has_last_seen = enemy.has_last_seen_player;
        ctx.should_retreat = cfg.ranged && dist < cfg.preferred_range_min;
        if (cfg.ranged) {
            ctx.can_attack = los && dist >= cfg.preferred_range_min && dist <= cfg.preferred_range_max;
        } else {
            ctx.can_attack = dist <= enemy.attack_range;
        }

        if (in_vision) {
            float face_dir = (to_player.x >= 0.f) ? 1.f : -1.f;
            em.scale.x = std::abs(em.scale.x) * face_dir;
            if (los) {
                enemy.last_seen_player = pm.position;
                enemy.has_last_seen_player = true;
            }
        }

        EnemyActionId action = enemy_decision_tree().evaluate(ctx);

        if (action == EnemyActionId::Attack) {
            enemy.chasing_last_seen = false;
            enemy.state = EnemyState::Attack;
            desired = 0.f;
            if (cfg.ranged) {
                if (los) enemy_try_ranged_attack(e, player, cfg);
            } else {
                enemy_try_attack_player(e, player);
            }
        } else if (action == EnemyActionId::Retreat) {
            enemy.chasing_last_seen = false;
            enemy.state = EnemyState::Chase;
            float dir = (to_player.x >= 0.f) ? 1.f : -1.f;
            desired = -dir;
        } else if (action == EnemyActionId::Chase) {
            enemy.chasing_last_seen = false;
            enemy.state = EnemyState::Chase;
            used_path = apply_path_movement(e, em, enemy, desired);
            if (!used_path) {
                if (registry.enemyPaths.has(e) && !registry.enemyPaths.get(e).path.success) {
                    desired = 0.f;
                } else {
                    float dir = (to_player.x >= 0.f) ? 1.f : -1.f;
                    desired = dir;
                }
            }
        } else if (action == EnemyActionId::ChaseLastSeen) {
            if (enemy.has_last_seen_player) {
                vec2 to_last = enemy.last_seen_player - em.position;
                float dist_last = glm::length(to_last);
                if (dist_last < PLATFORM_TILE_SIZE * 0.5f) {
                    enemy.has_last_seen_player = false;
                    enemy.chasing_last_seen = false;
                    enemy.state = EnemyState::Idle;
                    compute_patrol_movement(tile_grid, e, em, enemy, desired, patrol_jump);
                } else {
                    enemy.state = EnemyState::Chase;
                    enemy.chasing_last_seen = true;
                    used_path = apply_path_movement(e, em, enemy, desired);
                    if (!used_path) {
                        if (!registry.enemyPaths.has(e) || !registry.enemyPaths.get(e).path.success) {
                            enemy.has_last_seen_player = false;
                            enemy.chasing_last_seen = false;
                            enemy.state = EnemyState::Idle;
                            compute_patrol_movement(tile_grid, e, em, enemy, desired, patrol_jump);
                        } else {
                            float dir = (to_last.x >= 0.f) ? 1.f : -1.f;
                            desired = dir;
                        }
                    }
                }
            } else {
                enemy.state = EnemyState::Idle;
                enemy.chasing_last_seen = false;
                compute_patrol_movement(tile_grid, e, em, enemy, desired, patrol_jump);
            }
        } else {
            enemy.state = EnemyState::Idle;
            enemy.chasing_last_seen = false;
            compute_patrol_movement(tile_grid, e, em, enemy, desired, patrol_jump);
        }

        em.velocity.x = desired * em.move_speed;

        if (patrol_jump && is_on_ground(e)) {
            em.velocity.y = -em.jump_force;
        }

        if (!used_path && desired != 0.f && wall_ahead(e, desired) && is_on_ground(e)) {
            em.velocity.y = -em.jump_force;
        }
    }
}

void enemy_finalize_death(Entity enemy)
{
    if (!registry.enemies.has(enemy) || !registry.health.has(enemy))
        return;

    Enemy& e = registry.enemies.get(enemy);
    Health& health = registry.health.get(enemy);

    if (e.state == EnemyState::Dead)
        return;

    health.hp = 0.f;
    e.state = EnemyState::Dead;

    if (registry.motions.has(enemy)) 
    {
        registry.motions.get(enemy).velocity = vec2(0.f);
    }

    if (registry.renderRequests.has(enemy)) 
    {
        registry.renderRequests.get(enemy).used_texture = TEXTURE_ASSET_ID::ENEMY_DEAD;
    }

    if (registry.hitbox.has(enemy)) {
        const EnemyConfig& cfg = get_enemy_config(e.type);
        registry.hitbox.get(enemy).size = cfg.dead_hitbox;
    }

    if (registry.polygonHitboxes.has(enemy)) {
        auto& poly = registry.polygonHitboxes.get(enemy);

        poly.offset = {0.f, 0.f};

        poly.local_points = {
            {-40.f, -10.f},
            { 40.f, -10.f},
            { 48.f,   6.f},
            { 28.f,  16.f},
            {-28.f,  16.f},
            {-48.f,   6.f}
        };
    }

    if (registry.eliteWeakpointMarkers.has(enemy)) {
        const EliteWeakpointMarkers& markers = registry.eliteWeakpointMarkers.get(enemy);
        if (registry.motions.has(markers.left_marker) || registry.renderRequests.has(markers.left_marker)) {
            registry.remove_all_components_of(markers.left_marker);
        }
        if (registry.motions.has(markers.right_marker) || registry.renderRequests.has(markers.right_marker)) {
            registry.remove_all_components_of(markers.right_marker);
        }
    }

    if (!registry.deathTimer.has(enemy)) {
        DeathTimer& dt = registry.deathTimer.emplace(enemy);
        dt.timer = 3000.f;
    }

    if (registry.dropable.has(enemy) && registry.motions.has(enemy)) {
        const Dropable& dropable = registry.dropable.get(enemy);
        Item drop_item{};
        if (pick_weighted_item(dropable, drop_item)) {
            create_item_entity(registry.motions.get(enemy).position, drop_item);
        }
    }
}
