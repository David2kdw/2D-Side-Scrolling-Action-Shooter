#include "game/boss_system.hpp"
#include "game/boss_animation_system.hpp"
#include "game/yingxuan_skill_e_system.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace {
bool player_is_invincible(Entity player)
{
    if (registry.playerExecutions.has(player) && registry.playerExecutions.get(player).active) {
        return true;
    }

    if (!registry.dodges.has(player)) {
        return false;
    }

    const Dodge& dodge = registry.dodges.get(player);
    if (!dodge.active) {
        return false;
    }

    float elapsed_in_dodge = dodge.duration_ms - dodge.timer_ms;
    return elapsed_in_dodge <= dodge.invincible_ms;
}

void apply_player_hitstun(Entity player, float duration_ms)
{
    if (!registry.motions.has(player) || !registry.renderRequests.has(player)) {
        return;
    }

    RenderRequest& rr = registry.renderRequests.get(player);
    Motion& pm = registry.motions.get(player);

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

    rr.used_texture = TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ATTACKED;
    pm.velocity.x = 0.f;
}

void absorb_yingxuan_shield_damage(Entity player, float& damage)
{
    if (damage <= 0.f) return;
    if (!registry.characterIdentities.has(player)) return;
    if (registry.characterIdentities.get(player).type != CharacterType::Yingxuan) return;

    YingxuanSkillESystem yingxuan_skill_e_system;
    yingxuan_skill_e_system.absorb_damage(player, damage);
}

bool is_attack_allowed_in_phase(BossAttackId id, BossPhase phase)
{
    switch (phase) {
    case BossPhase::Phase1:
        return id == BossAttackId::Slam || id == BossAttackId::LungeShove;
    case BossPhase::Phase2:
        return id == BossAttackId::Slam || id == BossAttackId::LungeShove ||
            id == BossAttackId::DoubleCombo || id == BossAttackId::TurnSweep;
    case BossPhase::Phase3:
    case BossPhase::Finalize:
        return id != BossAttackId::None;
    default:
        return false;
    }
}

void clear_attack_state(BossFather& father)
{
    father.attack.active_attack = BossAttackId::None;
    father.attack.charge_rush_connected = false;
}

void sync_health_component(Entity entity, float hp)
{
    if (registry.health.has(entity)) {
        registry.health.get(entity).hp = hp;
    }
}

void create_boss_health_bar(Entity owner, vec2 size, vec2 offset, bool fill, bool is_core)
{
    Entity bar = Entity{};
    registry.bossHealthBars.emplace(bar);
    Motion& motion = registry.motions.emplace(bar);
    motion.position = {0.f, 0.f};
    motion.scale = size;

    BossHealthBar& health_bar = registry.bossHealthBars.get(bar);
    health_bar.owner = owner;
    health_bar.offset = offset;
    health_bar.size = size;
    health_bar.fill = fill;
    health_bar.is_core = is_core;

    registry.renderRequests.insert(bar, {
        fill ? TEXTURE_ASSET_ID::UI_RED : TEXTURE_ASSET_ID::UI_GRAY,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });
}

const char* get_attack_name(BossAttackId attack_id)
{
    switch (attack_id) {
    case BossAttackId::Slam: return "Slam";
    case BossAttackId::DoubleCombo: return "DoubleCombo";
    case BossAttackId::LungeShove: return "LungeShove";
    case BossAttackId::TurnSweep: return "TurnSweep";
    case BossAttackId::ChargeRush: return "ChargeRush";
    case BossAttackId::RapidCombo: return "RapidCombo";
    case BossAttackId::SummonAirTurrets: return "SummonAirTurrets";
    case BossAttackId::None:
    default:
        return "None";
    }
}

const char* get_phase_name(BossPhase phase)
{
    switch (phase) {
    case BossPhase::Phase1: return "Phase 1";
    case BossPhase::Phase2: return "Phase 2";
    case BossPhase::Phase3: return "Phase 3";
    case BossPhase::Finalize: return "Final Phase";
    default: return "Boss";
    }
}

float get_phase_attack_cooldown(BossPhase phase)
{
    switch (phase) {
    case BossPhase::Phase1: return 3.f;
    case BossPhase::Phase2: return 2.f;
    case BossPhase::Phase3:
    case BossPhase::Finalize: return 1.f;
    default: return 0.f;
    }
}

float get_body_block_radius_multiplier(BossPhase phase)
{
    switch (phase) {
    case BossPhase::Phase1: return 3.f;
    case BossPhase::Phase2: return 2.f;
    case BossPhase::Phase3:
    case BossPhase::Finalize: return 1.f;
    default: return 1.f;
    }
}

std::mt19937& boss_rng()
{
    static std::mt19937 rng(std::random_device{}());
    return rng;
}
}

void BossSystem::init(BossAnimationSystem* animation_system_arg)
{
    if (animation_system_arg != nullptr) {
        animation_system = animation_system_arg;
    }
    clear_attack_table();
    configure_phase1_attacks();
}

void BossSystem::spawn_fight(const BossSpawnConfig& cfg)
{
    if (phase_text_entity != Entity{} && registry.uiTexts.has(phase_text_entity)) {
        registry.remove_all_components_of(phase_text_entity);
        phase_text_entity = Entity{};
    }

    Entity father = Entity{};
    registry.bossFathers.emplace(father);
    Motion& father_motion = registry.motions.emplace(father);
    father_motion.position = cfg.father_position;
    father_motion.scale = cfg.father_scale;
    Hitbox& father_hitbox = registry.hitbox.emplace(father);
    father_hitbox.size = cfg.father_hitbox;
    father_hitbox.offset = cfg.father_hitbox_offset;
    Physics& father_physics = registry.physics.emplace(father);
    father_physics.gravity = cfg.father_gravity;
    father_physics.max_fall_speed = cfg.father_max_fall_speed;
    registry.health.emplace(father).hp = cfg.father_max_hp;
    registry.renderRequests.insert(father, {
        TEXTURE_ASSET_ID::BOSS_FATHER_IDLE_1,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });
    registry.bossAnimationStates.emplace(father);
    create_boss_health_bar(father, {160.f, 14.f}, {0.f, cfg.father_hitbox.y * 0.5f + 24.f}, false, false);
    create_boss_health_bar(father, {152.f, 8.f}, {0.f, cfg.father_hitbox.y * 0.5f + 24.f}, true, false);

    Entity core = Entity{};
    registry.bossChildCores.emplace(core);
    Motion& core_motion = registry.motions.emplace(core);
    core_motion.position = cfg.core_position;
    core_motion.scale = cfg.core_scale;
    Hitbox& core_hitbox = registry.hitbox.emplace(core);
    core_hitbox.size = cfg.core_hitbox;
    core_hitbox.offset = cfg.core_hitbox_offset;
    Physics& core_physics = registry.physics.emplace(core);
    core_physics.gravity = cfg.core_gravity;
    core_physics.max_fall_speed = cfg.core_max_fall_speed;
    registry.health.emplace(core).hp = cfg.core_max_hp;
    registry.renderRequests.insert(core, {
        TEXTURE_ASSET_ID::BOSS_SON_IDLE,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });
    registry.bossAnimationStates.emplace(core);
    create_boss_health_bar(core, {110.f, 12.f}, {0.f, cfg.core_hitbox.y * 0.5f + 22.f}, false, true);
    create_boss_health_bar(core, {102.f, 7.f}, {0.f, cfg.core_hitbox.y * 0.5f + 22.f}, true, true);

    BossFather& father_comp = registry.bossFathers.get(father);
    father_comp.child_core = core;
    father_comp.max_hp = cfg.father_max_hp;
    father_comp.hp = cfg.father_max_hp;
    father_comp.disabled_duration = cfg.father_disabled_duration;
    father_comp.body_block_radius = cfg.body_block_radius;

    BossChildCore& core_comp = registry.bossChildCores.get(core);
    core_comp.father = father;
    core_comp.max_hp = cfg.core_max_hp;
    core_comp.hp = cfg.core_max_hp;
    core_comp.heal_per_second = cfg.core_heal_per_second;
    core_comp.exposed_window = cfg.exposed_window;
    core_comp.shield.max_hp = cfg.shield_hp;
    core_comp.shield.hp = cfg.shield_hp;
    core_comp.shield.respawn_cooldown = cfg.shield_respawn_cooldown;

    if (!registry.bossFightStates.has(fight_state_entity)) {
        fight_state_entity = Entity{};
        registry.bossFightStates.emplace(fight_state_entity);
    }

    BossFightState& fight = registry.bossFightStates.get(fight_state_entity);
    fight.active = true;
    fight.phase = BossPhase::Phase1;
    fight.father = father;
    fight.core = core;
    fight.victory_pending = false;
    fight.final_interaction_ready = false;
    fight.attack_cooldown_timer = 0.f;

    phase_text_entity = Entity{};
    registry.bossUIElements.emplace(phase_text_entity);
    registry.uiComponents.emplace(phase_text_entity) = {GAME_SCREEN_ID::PLAYING_SCREEN, 300, true};
    registry.motions.emplace(phase_text_entity).position = {WINDOW_WIDTH_PX * 0.5f, 40.f};
    UIText& phase_text = registry.uiTexts.emplace(phase_text_entity);
    phase_text.text = "Phase 1";
    phase_text.color = {1.f, 1.f, 1.f};
    phase_text.scale = 0.65f;

    if (animation_system != nullptr) {
        animation_system->play_clip(father, BossAnimationClipId::Idle);
        animation_system->play_clip(core, BossAnimationClipId::CoreIdle);
    }
}

void BossSystem::step(float elapsed_ms, Entity player)
{
    if (!can_step_fight(player)) {
        return;
    }

    const float dt = elapsed_ms / 1000.f;
    update_father_disabled_state(dt);
    update_core_state(dt);
    update_core_animation();
    update_health_bars();
    update_father_memory(dt, player);
    if (phase_text_entity != Entity{} && registry.uiTexts.has(phase_text_entity)) {
        registry.uiTexts.get(phase_text_entity).text = get_phase_name(get_fight_state()->phase);
    }
    if (BossFightState* fight = get_fight_state()) {
        fight->attack_cooldown_timer = std::max(0.f, fight->attack_cooldown_timer - dt);
    }

    BossFather* father = get_father();
    if (father == nullptr) {
        update_air_turrets(elapsed_ms, player);
        return;
    }

    if (!father->disabled) {
        update_father_body_block(player);
    }
    resolve_father_player_collision(player);
    update_father_attack(player);
    update_air_turrets(elapsed_ms, player);
}

bool BossSystem::has_active_fight() const
{
    const BossFightState* fight = get_fight_state();
    return fight != nullptr && fight->active;
}

bool BossSystem::consume_screen_shake_request(float& duration_ms, float& amplitude)
{
    if (pending_shake_duration_ms <= 0.f || pending_shake_amplitude <= 0.f) {
        duration_ms = 0.f;
        amplitude = 0.f;
        return false;
    }

    duration_ms = pending_shake_duration_ms;
    amplitude = pending_shake_amplitude;
    pending_shake_duration_ms = 0.f;
    pending_shake_amplitude = 0.f;
    return true;
}

bool BossSystem::consume_final_execute_request()
{
    const bool requested = pending_final_execute_request;
    pending_final_execute_request = false;
    return requested;
}

Entity BossSystem::get_active_father() const
{
    const BossFightState* fight = get_fight_state();
    return (fight != nullptr) ? fight->father : Entity{};
}

Entity BossSystem::get_active_core() const
{
    const BossFightState* fight = get_fight_state();
    return (fight != nullptr) ? fight->core : Entity{};
}

void BossSystem::enter_phase(BossPhase phase)
{
    BossFightState* fight = get_fight_state();
    if (fight == nullptr) return;

    fight->phase = phase;
    clear_attack_table();
    switch (phase) {
    case BossPhase::Phase1:
        configure_phase1_attacks();
        break;
    case BossPhase::Phase2:
        configure_phase2_attacks();
        break;
    case BossPhase::Phase3:
    case BossPhase::Finalize:
        configure_phase3_attacks();
        break;
    }
}

void BossSystem::apply_core_damage(float damage)
{
    BossFightState* fight = get_fight_state();
    BossChildCore* core = get_core();
    if (fight == nullptr || core == nullptr) return;
    if (fight->phase == BossPhase::Finalize && fight->final_interaction_ready) {
        pending_final_execute_request = true;
        return;
    }
    if (CORE_SHIELD_BLOCKS_ALL_DAMAGE && core->shield.active) {
        apply_shield_damage(damage);
        return;
    }

    if (core->terminal) {
        return;
    }

    core->hp = std::max(0.f, core->hp - damage);
    sync_health_component(get_active_core(), core->hp);

    if (core->hp > 0.f) {
        return;
    }

    switch (fight->phase) {
    case BossPhase::Phase1:
        enter_phase(BossPhase::Phase2);
        core->hp = core->max_hp;
        core->exposed = false;
        core->exposed_timer = 0.f;
        core->shield.active = true;
        core->shield.hp = core->shield.max_hp;
        core->shield.respawn_timer = 0.f;
        sync_health_component(get_active_core(), core->hp);
        break;
    case BossPhase::Phase2:
        enter_phase(BossPhase::Phase3);
        core->hp = core->max_hp;
        core->exposed = false;
        core->exposed_timer = 0.f;
        core->shield.active = true;
        core->shield.hp = core->shield.max_hp;
        core->shield.respawn_timer = 0.f;
        sync_health_component(get_active_core(), core->hp);
        break;
    case BossPhase::Phase3:
    case BossPhase::Finalize:
        enter_phase(BossPhase::Finalize);
        enter_terminal_state();
        break;
    default:
        break;
    }
}

void BossSystem::apply_father_damage(float damage)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (father == nullptr) return;
    if (fight != nullptr && fight->phase == BossPhase::Finalize && fight->final_interaction_ready) {
        pending_final_execute_request = true;
        return;
    }
    if (father->disabled) return;
    father->hp = std::max(0.f, father->hp - damage);
    sync_health_component(get_active_father(), father->hp);
    if (father->hp <= 0.f) {
        father->disabled = true;
        father->disabled_timer = father->disabled_duration;
        clear_attack_state(*father);
        if (registry.motions.has(get_active_father())) {
            registry.motions.get(get_active_father()).velocity = {0.f, 0.f};
        }
        if (animation_system != nullptr) {
            animation_system->play_clip(get_active_father(), BossAnimationClipId::Disabled);
        }
    }
}

void BossSystem::activate_core_shield()
{
    BossChildCore* core = get_core();
    if (core == nullptr) return;
    core->shield.active = true;
    core->shield.hp = core->shield.max_hp;
}

void BossSystem::apply_shield_damage(float damage)
{
    BossChildCore* core = get_core();
    if (core == nullptr || !core->shield.active) return;

    core->shield.hp = std::max(0.f, core->shield.hp - damage);
    if (core->shield.hp <= 0.f) {
        core->shield.active = false;
        core->shield.respawn_timer = core->shield.respawn_cooldown;
        expose_core_temporarily(core->exposed_window);
    }
}

void BossSystem::expose_core_temporarily(float duration_s)
{
    BossChildCore* core = get_core();
    if (core == nullptr) return;
    core->exposed = true;
    core->exposed_timer = duration_s;
}

float BossSystem::get_phase_exposed_window(BossPhase phase) const
{
    switch (phase) {
    case BossPhase::Phase2:
        return PHASE2_EXPOSED_WINDOW_S;
    case BossPhase::Phase3:
    case BossPhase::Finalize:
        return PHASE3_EXPOSED_WINDOW_S;
    case BossPhase::Phase1:
    default:
        return 0.f;
    }
}

void BossSystem::enter_terminal_state()
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    BossChildCore* core = get_core();
    if (fight == nullptr || core == nullptr) return;
    core->terminal = true;
    core->shield.active = false;
    core->exposed = false;
    core->exposed_timer = 0.f;
    fight->final_interaction_ready = true;
    if (father != nullptr) {
        father->disabled = true;
        father->disabled_timer = 999999.f;
        clear_attack_state(*father);
        if (registry.motions.has(fight->father)) {
            registry.motions.get(fight->father).velocity = {0.f, 0.f};
        }
        if (animation_system != nullptr) {
            animation_system->play_clip(fight->father, BossAnimationClipId::Disabled);
        }
    }
}

bool BossSystem::can_player_bypass_father_with_dash(Entity player) const
{
    if (!registry.dodges.has(player)) {
        return false;
    }

    const Dodge& dodge = registry.dodges.get(player);
    return dodge.active;
}

bool BossSystem::begin_attack(BossAttackId attack_id, Entity player)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr) return false;
    if (father->disabled || father->attack.active_attack != BossAttackId::None) return false;
    if (!is_attack_allowed_in_phase(attack_id, fight->phase)) return false;

    const BossAttackDefinition& attack = get_attack_definition(attack_id);
    if (attack.id == BossAttackId::None) return false;

    father->attack.active_attack = attack_id;
    father->attack.last_attack = attack_id;
    father->attack.charge_rush_connected = false;
    father->last_attack_memory_timer = 2.5f;
    fight->attack_cooldown_timer = get_phase_attack_cooldown(fight->phase);
    if (animation_system != nullptr) {
        animation_system->play_clip(fight->father, attack.clip);
    }
    return true;
}

bool BossSystem::can_step_fight(Entity player) const
{
    const BossFightState* fight = get_fight_state();
    const BossFather* father = get_father();
    const BossChildCore* core = get_core();
    if (fight == nullptr || father == nullptr || core == nullptr) {
        return false;
    }
    if (!fight->active) {
        return false;
    }
    return registry.motions.has(player) &&
        registry.motions.has(fight->father) &&
        registry.motions.has(fight->core);
}

void BossSystem::update_father_disabled_state(float dt)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr || !father->disabled) {
        return;
    }

    if (registry.motions.has(fight->father)) {
        registry.motions.get(fight->father).velocity = {0.f, 0.f};
    }

    father->disabled_timer = std::max(0.f, father->disabled_timer - dt);
    if (father->disabled_timer > 0.f) {
        return;
    }

    father->disabled = false;
    father->hp = father->max_hp;
    sync_health_component(fight->father, father->hp);
    clear_attack_state(*father);
    if (animation_system != nullptr) {
        animation_system->play_clip(fight->father, BossAnimationClipId::Revive);
    }
}

void BossSystem::update_core_state(float dt)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    BossChildCore* core = get_core();
    if (fight == nullptr || father == nullptr || core == nullptr) {
        return;
    }

    core->shield.respawn_timer = std::max(0.f, core->shield.respawn_timer - dt);
    if (fight->phase != BossPhase::Phase1 && !core->shield.active && core->shield.respawn_timer <= 0.f) {
        activate_core_shield();
        core->exposed = false;
        core->exposed_timer = 0.f;
    }

    if (core->exposed) {
        core->exposed_timer = std::max(0.f, core->exposed_timer - dt);
        if (core->exposed_timer <= 0.f) {
            core->exposed = false;
        }
    }

    if (!father->disabled) {
        father->hp = std::min(father->max_hp, father->hp + core->heal_per_second * dt);
        sync_health_component(fight->father, father->hp);
    }
}

void BossSystem::update_core_animation() const
{
    if (animation_system == nullptr) {
        return;
    }

    const BossFightState* fight = get_fight_state();
    const BossFather* father = get_father();
    const BossChildCore* core = get_core();
    if (fight == nullptr || father == nullptr || core == nullptr) {
        return;
    }

    if (father->disabled) {
        animation_system->play_clip(fight->father, BossAnimationClipId::Disabled, false);
    }

    if (core->terminal) {
        animation_system->play_clip(fight->core, BossAnimationClipId::CoreTerminal, false);
    } else if (core->shield.active) {
        animation_system->play_clip(fight->core, BossAnimationClipId::CoreShielded, false);
    } else if (core->exposed) {
        animation_system->play_clip(fight->core, BossAnimationClipId::CoreExposed, false);
    } else {
        animation_system->play_clip(fight->core, BossAnimationClipId::CoreIdle, false);
    }
}

void BossSystem::update_health_bars() const
{
    for (Entity bar : registry.bossHealthBars.entities) {
        if (!registry.bossHealthBars.has(bar) || !registry.motions.has(bar)) {
            continue;
        }

        const BossHealthBar& health_bar = registry.bossHealthBars.get(bar);
        if (!registry.motions.has(health_bar.owner)) {
            continue;
        }

        const Motion& owner_motion = registry.motions.get(health_bar.owner);
        Motion& bar_motion = registry.motions.get(bar);
        bar_motion.position = owner_motion.position + health_bar.offset;

        float ratio = 1.f;
        if (health_bar.is_core && registry.bossChildCores.has(health_bar.owner)) {
            const BossChildCore& core = registry.bossChildCores.get(health_bar.owner);
            ratio = (core.max_hp > 0.f) ? std::clamp(core.hp / core.max_hp, 0.f, 1.f) : 0.f;
        } else if (!health_bar.is_core && registry.bossFathers.has(health_bar.owner)) {
            const BossFather& father = registry.bossFathers.get(health_bar.owner);
            ratio = (father.max_hp > 0.f) ? std::clamp(father.hp / father.max_hp, 0.f, 1.f) : 0.f;
        }

        if (!health_bar.fill) {
            bar_motion.scale = health_bar.size;
            continue;
        }

        const float width = health_bar.size.x * ratio;
        bar_motion.scale = {width, health_bar.size.y};
        const float left_edge = owner_motion.position.x + health_bar.offset.x - health_bar.size.x * 0.5f;
        bar_motion.position.x = left_edge + width * 0.5f;
    }
}

void BossSystem::update_father_memory(float dt, Entity player)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr) {
        return;
    }
    if (!registry.motions.has(fight->father) || !registry.motions.has(fight->core) || !registry.motions.has(player)) {
        return;
    }

    father->last_attack_memory_timer = std::max(0.f, father->last_attack_memory_timer - dt);
    father->recent_behind_time = std::max(0.f, father->recent_behind_time - dt);
    father->recent_dash_through_time = std::max(0.f, father->recent_dash_through_time - dt);
    father->recent_core_pressure_time = std::max(0.f, father->recent_core_pressure_time - dt);

    const Motion& father_motion = registry.motions.get(fight->father);
    const Motion& core_motion = registry.motions.get(fight->core);
    const Motion& player_motion = registry.motions.get(player);

    const bool player_behind =
        (core_motion.position.x - father_motion.position.x) *
        (player_motion.position.x - father_motion.position.x) < 0.f;
    if (player_behind) {
        father->recent_behind_time = 1.5f;
    }

    if (glm::length(player_motion.position - core_motion.position) <= father->body_block_radius * 1.25f) {
        father->recent_core_pressure_time = 1.5f;
    }

    if (registry.dodges.has(player) && registry.dodges.get(player).active) {
        const float core_side = core_motion.position.x - father_motion.position.x;
        const float player_side = player_motion.position.x - father_motion.position.x;
        if (core_side * player_side < 0.f || std::abs(player_side) < 48.f) {
            father->recent_dash_through_time = 1.2f;
        }
    }
}

void BossSystem::update_father_attack(Entity player)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr) {
        return;
    }

    if (father->attack.active_attack != BossAttackId::None) {
        if (registry.motions.has(fight->father) && registry.motions.has(player) && animation_system != nullptr) {
            Motion& father_motion = registry.motions.get(fight->father);
            const Motion& player_motion = registry.motions.get(player);
            const float chase_dir = (player_motion.position.x >= father_motion.position.x) ? 1.f : -1.f;
            const BossAnimationClipId active_clip = animation_system->get_active_clip(fight->father);

            father_motion.velocity.x = 0.f;

            const auto in_keyframe_window = [&](BossKeyframeId start, BossKeyframeId end) {
                return animation_system->has_reached_keyframe(fight->father, start) &&
                    !animation_system->has_reached_keyframe(fight->father, end);
            };

            switch (father->attack.active_attack) {
            case BossAttackId::LungeShove:
                if (in_keyframe_window(BossKeyframeId::LungeStart, BossKeyframeId::RecoveryStart)) {
                    father_motion.velocity.x = 480.f * chase_dir;
                }
                break;
            case BossAttackId::RapidCombo:
                if (in_keyframe_window(BossKeyframeId::Hit1Start, BossKeyframeId::RecoveryStart)) {
                    father_motion.velocity.x = 220.f * chase_dir;
                }
                break;
            case BossAttackId::ChargeRush:
                if (active_clip == BossAnimationClipId::ChargeRush &&
                    in_keyframe_window(BossKeyframeId::DashStart, BossKeyframeId::DashEnd)) {
                    father_motion.velocity.x = 720.f * chase_dir;

                    if (registry.hitbox.has(fight->father) && registry.hitbox.has(player)) {
                        const Hitbox& father_hitbox = registry.hitbox.get(fight->father);
                        const Hitbox& player_hitbox = registry.hitbox.get(player);
                        const vec2 father_center = father_motion.position + father_hitbox.offset;
                        const vec2 player_center = player_motion.position + player_hitbox.offset;
                        const vec2 delta = player_center - father_center;
                        const vec2 overlap =
                            (father_hitbox.size + player_hitbox.size) * 0.5f -
                            vec2(std::abs(delta.x), std::abs(delta.y));

                        if (overlap.x > 0.f && overlap.y > 0.f) {
                            father_motion.velocity.x = 0.f;
                            father->attack.charge_rush_connected = true;
                            animation_system->play_clip(fight->father, BossAnimationClipId::ChargeRushImpact);
                        }
                    }
                }
                break;
            case BossAttackId::None:
            case BossAttackId::Slam:
            case BossAttackId::DoubleCombo:
            case BossAttackId::TurnSweep:
            case BossAttackId::SummonAirTurrets:
            default:
                break;
            }

            if (std::abs(father_motion.velocity.x) > 0.01f) {
                father_motion.scale.x = std::abs(father_motion.scale.x) * chase_dir;
            }
        }

        resolve_attack_hits(player);
        if (animation_system != nullptr && animation_system->is_clip_finished(fight->father)) {
            if (registry.motions.has(fight->father)) {
                registry.motions.get(fight->father).velocity.x = 0.f;
            }
            clear_attack_state(*father);
            animation_system->play_clip(fight->father, BossAnimationClipId::Idle);
        }
        return;
    }

    if (father->disabled) {
        return;
    }
    if (fight->attack_cooldown_timer > 0.f) {
        return;
    }

    const BossAttackId next_attack = select_attack(player);
    const BossAttackDefinition& attack = get_attack_definition(next_attack);
    if (attack.id == BossAttackId::None) {
        return;
    }

    const Motion& father_motion = registry.motions.get(fight->father);
    const Motion& player_motion = registry.motions.get(player);
    const bool skip_range_check =
        father != nullptr &&
        father->attack.active_attack == BossAttackId::ChargeRush &&
        father->attack.charge_rush_connected;
    if (!skip_range_check && glm::length(player_motion.position - father_motion.position) > attack.engage_radius) {
        return;
    }

    const float slam_score = score_attack(BossAttackId::Slam, player);
    const float lunge_score = score_attack(BossAttackId::LungeShove, player);
    const float double_score = score_attack(BossAttackId::DoubleCombo, player);
    const float sweep_score = score_attack(BossAttackId::TurnSweep, player);
    const float rush_score = score_attack(BossAttackId::ChargeRush, player);
    const float rapid_score = score_attack(BossAttackId::RapidCombo, player);

    if (begin_attack(next_attack, player) && registry.motions.has(fight->father)) {
        std::cout << "[BOSS] scores"
            << " Slam=" << slam_score
            << " LungeShove=" << lunge_score
            << " DoubleCombo=" << double_score
            << " TurnSweep=" << sweep_score
            << " ChargeRush=" << rush_score
            << " RapidCombo=" << rapid_score
            << " selected=" << get_attack_name(next_attack)
            << std::endl;
        registry.motions.get(fight->father).velocity.x = 0.f;
    }
}

void BossSystem::resolve_attack_hits(Entity player)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr || animation_system == nullptr) {
        return;
    }

    const BossAttackDefinition& attack = get_attack_definition(father->attack.active_attack);
    for (BossKeyframeId keyframe : attack.hit_keyframes) {
        if (keyframe == BossKeyframeId::None) {
            continue;
        }
        if (animation_system->consume_keyframe_event(fight->father, keyframe)) {
            pending_shake_duration_ms = std::max(pending_shake_duration_ms, 180.f);
            pending_shake_amplitude = std::max(pending_shake_amplitude, 16.f);
            apply_attack_hit_to_player(player, attack);
        }
    }
}

void BossSystem::apply_attack_hit_to_player(Entity player, const BossAttackDefinition& attack)
{
    BossFightState* fight = get_fight_state();
    if (fight == nullptr || !registry.health.has(player) || player_is_invincible(player)) {
        return;
    }

    const Motion& father_motion = registry.motions.get(fight->father);
    const Motion& player_motion = registry.motions.get(player);
    if (glm::length(player_motion.position - father_motion.position) > attack.engage_radius) {
        return;
    }

    float damage = attack.damage;
    absorb_yingxuan_shield_damage(player, damage);

    Health& hp = registry.health.get(player);
    if (damage > 0.f) {
        hp.hp = std::max(0.f, hp.hp - damage);
        apply_player_hitstun(player, attack.hitstun_ms);
    }

    // TODO: implement boss knockback through a  player-side interface
    // directly writing player velocity here does not currently produce the intended
    // horizontal knockback behavior
    (void)attack.knockback_strength;
}

BossAttackId BossSystem::select_attack(Entity player) const
{
    BossAttackId best_attack = BossAttackId::Slam;
    float best_score = -100000.f;
    std::array<std::pair<BossAttackId, float>, 6> weighted_candidates{};
    size_t weighted_count = 0;
    float total_weight = 0.f;

    for (BossAttackId candidate : {
        BossAttackId::Slam,
        BossAttackId::LungeShove,
        BossAttackId::DoubleCombo,
        BossAttackId::TurnSweep,
        BossAttackId::ChargeRush,
        BossAttackId::RapidCombo
    }) {
        const float score = score_attack(candidate, player);
        if (score > best_score) {
            best_score = score;
            best_attack = candidate;
        }
        if (score > 0.f) {
            weighted_candidates[weighted_count++] = {candidate, score};
            total_weight += score;
        }
    }

    if (weighted_count > 0 && total_weight > 0.f) {
        std::uniform_real_distribution<float> dist(0.f, total_weight);
        float roll = dist(boss_rng());
        for (size_t i = 0; i < weighted_count; ++i) {
            roll -= weighted_candidates[i].second;
            if (roll <= 0.f) {
                return weighted_candidates[i].first;
            }
        }
        return weighted_candidates[weighted_count - 1].first;
    }

    return best_attack;
}

float BossSystem::score_attack(BossAttackId attack_id, Entity player) const
{
    const BossFightState* fight = get_fight_state();
    const BossFather* father = get_father();
    if (fight == nullptr || father == nullptr) {
        return -100000.f;
    }
    if (!registry.motions.has(fight->father) || !registry.motions.has(fight->core) || !registry.motions.has(player)) {
        return -100000.f;
    }

    const Motion& father_motion = registry.motions.get(fight->father);
    const Motion& player_motion = registry.motions.get(player);
    const Motion& core_motion = registry.motions.get(fight->core);

    const float dist_to_player = glm::length(player_motion.position - father_motion.position);
    const float dist_to_core = glm::length(player_motion.position - core_motion.position);
    const bool player_behind =
        (core_motion.position.x - father_motion.position.x) *
        (player_motion.position.x - father_motion.position.x) < 0.f;
    const bool pressuring_core =
        dist_to_core <= father->body_block_radius * 1.25f ||
        father->recent_core_pressure_time > 0.f;
    const bool recent_behind = player_behind || father->recent_behind_time > 0.f;
    const bool recent_dash_through = father->recent_dash_through_time > 0.f;
    const bool player_in_front = !player_behind;

    if (!is_attack_allowed_in_phase(attack_id, fight->phase)) {
        return -100000.f;
    }

    float score = 0.f;
    switch (attack_id) {
    case BossAttackId::Slam:
        score = 24.f;
        if (dist_to_player >= 70.f && dist_to_player <= 155.f) score += 22.f;
        if (pressuring_core) score += 18.f;
        if (fight->phase == BossPhase::Phase1) score += 12.f;
        break;
    case BossAttackId::LungeShove:
        score = 10.f;
        if (dist_to_player <= 140.f) score += 16.f;
        if (dist_to_player >= 70.f && dist_to_player <= 165.f) score += 8.f;
        if (pressuring_core) score += 14.f;
        if (player_in_front) score += 4.f;
        if (fight->phase == BossPhase::Phase1 && dist_to_player < 75.f) score -= 8.f;
        break;
    case BossAttackId::DoubleCombo:
        score = 16.f;
        if (dist_to_player <= 120.f) score += 28.f;
        if (player_in_front) score += 12.f;
        if (fight->phase == BossPhase::Phase2) score += 8.f;
        break;
    case BossAttackId::TurnSweep:
        score = 0.f;
        if (recent_behind) score += 28.f;
        if (player_behind) score += 12.f;
        if (recent_dash_through) score += 14.f;
        if (dist_to_player <= 160.f) score += 8.f;
        else if (dist_to_player > 200.f) score -= 18.f;
        if (player_in_front && !recent_dash_through) score -= 16.f;
        break;
    case BossAttackId::ChargeRush:
        score = 18.f;
        if (pressuring_core) score -= 4.f;
        if (player_behind) score -= 6.f;
        if (recent_dash_through) score += 6.f;
        break;
    case BossAttackId::RapidCombo:
        score = 12.f;
        if (dist_to_player <= 125.f) score += 30.f;
        if (player_in_front) score += 12.f;
        if (recent_dash_through) score += 12.f;
        break;
    case BossAttackId::None:
    case BossAttackId::SummonAirTurrets:
    default:
        return -100000.f;
    }

    if (father->attack.last_attack == attack_id) {
        score -= (father->last_attack_memory_timer > 0.f) ? 36.f : 16.f;
    }
    return score;
}

void BossSystem::update_father_body_block(Entity player)
{
    BossFightState* fight = get_fight_state();
    BossFather* father = get_father();
    if (fight == nullptr || father == nullptr) return;
    if (!registry.motions.has(player) || !registry.motions.has(fight->father)) return;

    Motion& father_motion = registry.motions.get(fight->father);
    const Motion& player_motion = registry.motions.get(player);

    vec2 target = player_motion.position;
    target.x += std::clamp(player_motion.velocity.x * 0.22f, -48.f, 48.f);

    const float delta_x = target.x - father_motion.position.x;
    const float abs_delta_x = std::abs(delta_x);
    float desired_speed = 0.f;
    if (abs_delta_x > 180.f) desired_speed = 300.f;
    else if (abs_delta_x > 80.f) desired_speed = 220.f;
    else if (abs_delta_x > 18.f) desired_speed = 130.f;

    father_motion.velocity.x = (abs_delta_x > 1.f) ? desired_speed * ((delta_x >= 0.f) ? 1.f : -1.f) : 0.f;
    if (std::abs(father_motion.velocity.x) > 0.01f) {
        father_motion.scale.x = std::abs(father_motion.scale.x) * ((father_motion.velocity.x >= 0.f) ? 1.f : -1.f);
    }

    if (animation_system != nullptr && father->attack.active_attack == BossAttackId::None && !father->disabled) {
        BossAnimationClipId desired = (std::abs(father_motion.velocity.x) > 20.f)
            ? BossAnimationClipId::Walk
            : BossAnimationClipId::Idle;
        animation_system->play_clip(fight->father, desired, false);
    }
}

void BossSystem::resolve_father_player_collision(Entity player)
{
    BossFightState* fight = get_fight_state();
    if (fight == nullptr) return;
    if (!registry.motions.has(player) || !registry.hitbox.has(player)) return;
    if (!registry.motions.has(fight->father) || !registry.hitbox.has(fight->father)) return;
    if (can_player_bypass_father_with_dash(player)) return;

    Motion& pm = registry.motions.get(player);
    Hitbox& ph = registry.hitbox.get(player);
    Motion& fm = registry.motions.get(fight->father);
    Hitbox& fh = registry.hitbox.get(fight->father);

    const vec2 player_center = pm.position + ph.offset;
    const vec2 father_center = fm.position + fh.offset;
    const vec2 delta = player_center - father_center;
    const vec2 overlap = (ph.size + fh.size) * 0.5f - vec2(std::abs(delta.x), std::abs(delta.y));

    if (overlap.x <= 0.f || overlap.y <= 0.f) {
        return;
    }

    const float player_top = player_center.y - ph.size.y * 0.5f;
    const float player_bottom = player_center.y + ph.size.y * 0.5f;
    const float father_top = father_center.y - fh.size.y * 0.5f;
    const float father_bottom = father_center.y + fh.size.y * 0.5f;

    const bool player_clearly_above = player_bottom <= father_top + 8.f;
    const bool player_clearly_below = player_top >= father_bottom - 8.f;
    const bool prefer_vertical = (player_clearly_above || player_clearly_below) && overlap.y < overlap.x;

    if (!prefer_vertical) {
        const float separation_bias = 0.5f;
        const float push_x = (delta.x >= 0.f) ? (overlap.x + separation_bias) : -(overlap.x + separation_bias);
        pm.position.x += push_x;

        const bool moving_into_father =
            (push_x > 0.f && pm.velocity.x < 0.f) ||
            (push_x < 0.f && pm.velocity.x > 0.f);
        if (moving_into_father) {
            pm.velocity.x = 0.f;
        }
    } else {
        const float push_y = (delta.y >= 0.f) ? overlap.y : -overlap.y;
        pm.position.y += push_y;
        if (push_y < 0.f) {
            pm.velocity.y = std::max(pm.velocity.y, 0.f);
        } else {
            pm.velocity.y = std::min(pm.velocity.y, 0.f);
        }
    }
}

void BossSystem::begin_slam()
{
    begin_attack(BossAttackId::Slam, Entity{});
}

void BossSystem::begin_double_combo()
{
    begin_attack(BossAttackId::DoubleCombo, Entity{});
}

void BossSystem::begin_lunge_shove()
{
    begin_attack(BossAttackId::LungeShove, Entity{});
}

void BossSystem::begin_turn_sweep()
{
    begin_attack(BossAttackId::TurnSweep, Entity{});
}

void BossSystem::begin_charge_rush()
{
    begin_attack(BossAttackId::ChargeRush, Entity{});
}

void BossSystem::begin_rapid_combo()
{
    begin_attack(BossAttackId::RapidCombo, Entity{});
}

void BossSystem::spawn_air_turret(vec2 position, float lifetime_s, float fire_interval_s)
{
    BossFightState* fight = get_fight_state();
    if (fight == nullptr) return;

    Entity turret = Entity{};
    registry.bossTurrets.emplace(turret);
    registry.motions.emplace(turret).position = position;

    BossTurret& turret_comp = registry.bossTurrets.get(turret);
    turret_comp.owner_father = fight->father;
    turret_comp.lifetime = lifetime_s;
    turret_comp.fire_interval = fire_interval_s;
    turret_comp.fire_timer = fire_interval_s;
    turret_comp.active = true;
}

void BossSystem::update_air_turrets(float elapsed_ms, Entity player)
{
    (void)player;
    float dt = elapsed_ms / 1000.f;
    for (uint i = 0; i < registry.bossTurrets.size(); ) {
        Entity turret = registry.bossTurrets.entities[i];
        BossTurret& turret_comp = registry.bossTurrets.get(turret);
        turret_comp.lifetime -= dt;
        turret_comp.fire_timer = std::max(0.f, turret_comp.fire_timer - dt);
        if (turret_comp.lifetime <= 0.f) {
            registry.remove_all_components_of(turret);
            continue;
        }
        ++i;
    }
}

void BossSystem::configure_phase1_attacks()
{
    register_attack(SLAM_ATTACK);
    register_attack(LUNGE_SHOVE_ATTACK);
}

void BossSystem::configure_phase2_attacks()
{
    configure_phase1_attacks();
    register_attack(DOUBLE_COMBO_ATTACK);
    register_attack(TURN_SWEEP_ATTACK);
}

void BossSystem::configure_phase3_attacks()
{
    configure_phase2_attacks();
    register_attack(CHARGE_RUSH_ATTACK);
    register_attack(RAPID_COMBO_ATTACK);
}

const BossAttackDefinition& BossSystem::get_attack_definition(BossAttackId attack_id) const
{
    for (const BossAttackDefinition& definition : attack_definitions) {
        if (definition.id == attack_id) {
            return definition;
        }
    }
    static BossAttackDefinition empty{};
    return empty;
}

BossPhase BossSystem::get_current_phase() const
{
    const BossFightState* fight = get_fight_state();
    if (fight == nullptr) 
        return BossPhase::Phase1;
    return fight->phase;
}

BossFightState* BossSystem::get_fight_state()
{
    return registry.bossFightStates.has(fight_state_entity)
        ? &registry.bossFightStates.get(fight_state_entity)
        : nullptr;
}

const BossFightState* BossSystem::get_fight_state() const
{
    return registry.bossFightStates.has(fight_state_entity)
        ? &registry.bossFightStates.get(fight_state_entity)
        : nullptr;
}

BossFather* BossSystem::get_father()
{
    BossFightState* fight = get_fight_state();
    return (fight != nullptr && registry.bossFathers.has(fight->father))
        ? &registry.bossFathers.get(fight->father)
        : nullptr;
}

const BossFather* BossSystem::get_father() const
{
    const BossFightState* fight = get_fight_state();
    return (fight != nullptr && registry.bossFathers.has(fight->father))
        ? &registry.bossFathers.get(fight->father)
        : nullptr;
}

BossChildCore* BossSystem::get_core()
{
    BossFightState* fight = get_fight_state();
    return (fight != nullptr && registry.bossChildCores.has(fight->core))
        ? &registry.bossChildCores.get(fight->core)
        : nullptr;
}

const BossChildCore* BossSystem::get_core() const
{
    const BossFightState* fight = get_fight_state();
    return (fight != nullptr && registry.bossChildCores.has(fight->core))
        ? &registry.bossChildCores.get(fight->core)
        : nullptr;
}

void BossSystem::clear_attack_table()
{
    attack_definitions.clear();
}

void BossSystem::register_attack(const BossAttackDefinition& definition)
{
    for (BossAttackDefinition& existing : attack_definitions) {
        if (existing.id == definition.id) {
            existing = definition;
            return;
        }
    }
    attack_definitions.push_back(definition);
}
