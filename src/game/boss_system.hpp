#pragma once
#include <array>

#include "engine/common/common.hpp"
#include "game/registry.hpp"

class BossAnimationSystem;

struct BossSpawnConfig {
    vec2 father_position = {0.f, 0.f};
    vec2 core_position = {0.f, 0.f};
    vec2 father_scale = {160.f, 220.f};
    vec2 father_hitbox = {120.f, 220.f};
    vec2 father_hitbox_offset = {0.f, 0.f};
    vec2 core_scale = {96.f, 96.f};
    vec2 core_hitbox = {72.f, 72.f};
    vec2 core_hitbox_offset = {0.f, 0.f};
    float father_max_hp = 2000.f;
    float core_max_hp = 350.f;
    float father_disabled_duration = 10.f;
    float body_block_radius = 300.f;
    float core_heal_per_second = 12.f;
    float shield_hp = 150.f;
    float shield_respawn_cooldown = 8.f;
    float exposed_window = 3.f;
    float father_gravity = 1200.f;
    float father_max_fall_speed = 800.f;
    float core_gravity = 0.f;
    float core_max_fall_speed = 0.f;
};

struct BossAttackDefinition {
    BossAttackId id = BossAttackId::None;
    BossAnimationClipId clip = BossAnimationClipId::Idle;
    float engage_radius = 0.f;
    float damage = 0.f;
    float hitstun_ms = 0.f;
    float knockback_strength = 0.f;
    std::array<BossKeyframeId, 4> hit_keyframes = {
        BossKeyframeId::None,
        BossKeyframeId::None,
        BossKeyframeId::None,
        BossKeyframeId::None
    };
};

class BossSystem {
public:
    static constexpr float PHASE2_EXPOSED_WINDOW_S = 6.f;
    static constexpr float PHASE3_EXPOSED_WINDOW_S = 3.f;
    static constexpr bool CORE_SHIELD_BLOCKS_ALL_DAMAGE = true;
    static constexpr bool FATHER_BLOCKS_WHILE_DISABLED = true;

    inline static constexpr BossAttackDefinition SLAM_ATTACK = {
        BossAttackId::Slam,
        BossAnimationClipId::Slam,
        110.f,
        24.f,
        220.f,
        560.f,
        { BossKeyframeId::HitStart, BossKeyframeId::None, BossKeyframeId::None, BossKeyframeId::None }
    };
    inline static constexpr BossAttackDefinition DOUBLE_COMBO_ATTACK = {
        BossAttackId::DoubleCombo,
        BossAnimationClipId::DoubleCombo,
        100.f,
        18.f,
        220.f,
        720.f,
        { BossKeyframeId::FirstHitStart, BossKeyframeId::SecondHitStart, BossKeyframeId::None, BossKeyframeId::None }
    };
    inline static constexpr BossAttackDefinition LUNGE_SHOVE_ATTACK = {
        BossAttackId::LungeShove,
        BossAnimationClipId::LungeShove,
        110.f,
        10.f,
        220.f,
        420.f,
        { BossKeyframeId::PushStart, BossKeyframeId::None, BossKeyframeId::None, BossKeyframeId::None }
    };
    inline static constexpr BossAttackDefinition TURN_SWEEP_ATTACK = {
        BossAttackId::TurnSweep,
        BossAnimationClipId::TurnSweep,
        150.f,
        16.f,
        220.f,
        640.f,
        { BossKeyframeId::SweepHitStart, BossKeyframeId::None, BossKeyframeId::None, BossKeyframeId::None }
    };
    inline static constexpr BossAttackDefinition CHARGE_RUSH_ATTACK = {
        BossAttackId::ChargeRush,
        BossAnimationClipId::ChargeRush,
        600.f,
        22.f,
        220.f,
        840.f,
        { BossKeyframeId::ImpactStart, BossKeyframeId::None, BossKeyframeId::None, BossKeyframeId::None }
    };
    inline static constexpr BossAttackDefinition RAPID_COMBO_ATTACK = {
        BossAttackId::RapidCombo,
        BossAnimationClipId::RapidCombo,
        110.f,
        12.f,
        220.f,
        480.f,
        { BossKeyframeId::Hit1Start, BossKeyframeId::Hit2Start, BossKeyframeId::Hit3Start, BossKeyframeId::Hit4Start }
    };

    void init(BossAnimationSystem* animation_system = nullptr);

    void spawn_fight(const BossSpawnConfig& cfg);

    void step(float elapsed_ms, Entity player);

    bool has_active_fight() const;
    Entity get_active_father() const;
    Entity get_active_core() const;
    bool consume_screen_shake_request(float& duration_ms, float& amplitude);
    bool consume_final_execute_request();

    void enter_phase(BossPhase phase);

    // Applies damage to the core. Intended to be called by combat systems once the core becomes a valid target
    void apply_core_damage(float damage);

    // Applies damage to the father. Reaching zero HP disables the father temporarily
    void apply_father_damage(float damage);

    // Starts the core shield if the shield is off cooldown and not already active.
    void activate_core_shield();

    // Applies shield damage. When the shield breaks, the core enters a short exposed window.
    void apply_shield_damage(float damage);

    // Opens the exposed window after shield break
    void expose_core_temporarily(float duration_s);

    // Returns the exposed-window duration for the requested phase
    float get_phase_exposed_window(BossPhase phase) const;

    // Marks the core as having reached its terminal state, after which a final explicit interaction or scripted finisher can resolve the fight
    void enter_terminal_state();

    // Returns true if dash-based passthrough can work when the father is body-blocking
    bool can_player_bypass_father_with_dash(Entity player) const;

    // Repositions the father between the player and the child core.
    void update_father_body_block(Entity player);

    // Attack: Slam
    // Single overhead strike. The father raises an arm first, then crashes down with strong
    // knockback meant to push the player away from the core
    void begin_slam();

    // Attack: Double Combo
    // Two-stage combo. First a close horizontal swing, then after a short gap a heavy
    // smash that punishes players who stay in range to greed damage
    void begin_double_combo();

    // Attack: Lunge Shove
    // A short forward burst used to protect the child and shove the player away.
    // Deals low damage, but applies strong knockback.
    void begin_lunge_shove();

    // Attack: Turn Sweep
    // Anti-flank. Used when the player repeatedly circles behind the father, the boss
    // spins in place and sweeps a large area to reassert space.
    void begin_turn_sweep();

    // Attack: Charge Rush
    // Mid-range burst forward that launches the player away from the core and quickly closes space
    void begin_charge_rush();

    // Attack: Rapid Combo
    // A high-pressure sequence of four melee hits
    void begin_rapid_combo();

    // Turret: spawns a boss-owned air turret for later boss phases.
    // Turrets are stationary and with periodic firing
    void spawn_air_turret(vec2 position, float lifetime_s, float fire_interval_s);

    // updates all active boss-owned air turrets
    void update_air_turrets(float elapsed_ms, Entity player);

    // Initializes the phase-1 attack table. Phase 1 only allows Slam and Lunge Shove.
    void configure_phase1_attacks();

    // Initializes the phase-2 attack table. Phase 2 adds Double Combo and Turn Sweep.
    void configure_phase2_attacks();

    // Initializes the phase-3 attack table. Phase 3 adds Charge Rush and Rapid Combo.
    void configure_phase3_attacks();

    // Returns the values for an attack
    const BossAttackDefinition& get_attack_definition(BossAttackId attack_id) const;

    // get the current phase
    BossPhase get_current_phase() const;

private:
    BossFightState* get_fight_state();
    const BossFightState* get_fight_state() const;

    BossFather* get_father();
    const BossFather* get_father() const;

    BossChildCore* get_core();
    const BossChildCore* get_core() const;

    bool begin_attack(BossAttackId attack_id, Entity player);
    bool can_step_fight(Entity player) const;
    void update_father_disabled_state(float dt);
    void update_core_state(float dt);
    void update_core_animation() const;
    void update_health_bars() const;
    void update_father_memory(float dt, Entity player);
    void update_father_attack(Entity player);
    void resolve_attack_hits(Entity player);
    void apply_attack_hit_to_player(Entity player, const BossAttackDefinition& attack);
    BossAttackId select_attack(Entity player) const;
    float score_attack(BossAttackId attack_id, Entity player) const;
    void resolve_father_player_collision(Entity player);
    void clear_attack_table();
    void register_attack(const BossAttackDefinition& definition);

    BossAnimationSystem* animation_system = nullptr;
    std::vector<BossAttackDefinition> attack_definitions;
    Entity fight_state_entity = Entity{};
    Entity phase_text_entity = Entity{};
    float pending_shake_duration_ms = 0.f;
    float pending_shake_amplitude = 0.f;
    bool pending_final_execute_request = false;
};
