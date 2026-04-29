#pragma once
#include <array>
#include <map>
#include <memory_resource>
#include <string>

#include "item.hpp"
#include "engine/common/common.hpp"
#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/path_types.hpp"

// Player component

// All data relevant to the shape and motion of entities
struct Motion {
    vec2  position = { 0, 0 };
    float angle    = 0;
    vec2  velocity = { 0, 0 };
    vec2  scale    = { 10, 10 };
    float move_speed = 300.f;
    float jump_force = 800.f;      // Initial upward velocity when jumping
    float acceleration = 2000.f;
    float deceleration = 2500.f;
};

// Stucture to store collision information
struct Collision
{
    // Note, the first object is stored in the ECS container.entities
    Entity other; // the second object involved in the collision
    Collision(Entity& other) { this->other = other; };
};

// Data structure for toggling debug mode
struct Debug {
    bool in_debug_mode = 0;
    bool in_freeze_mode = 0;
};
extern Debug debugging;

// Sets the brightness of the screen
struct ScreenState
{
    float darken_screen_factor = -1;
    float vignette_factor = 0.f;
};

struct PollutionState {
    float value = 0.f; // 0..100
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent
{
    // Note, an empty struct has size 1
};

struct Player {
    // placeholder type
    int magic_capacity = 30;
    int current_magic = 30;
    bool is_grounded = false;
    bool can_jump = true;
    float shoot_cd = 0.f;
    float reload_cd = 0.f;
    float precision_shoot_cd = 0.f;

    bool reload_pending = false;
    bool disable_auto_reload = false;

    float hip_fire_anim_ms = 0.f;
    int hip_fire_run_frame = 0;
    float hip_fire_run_frame_ms = 0.f;
};

enum class EnemyState {
    Idle,
    Chase,
    Attack,
    Stunned,
    Dead
};

enum class EnemyType {
    Basic = 0,
    Heavy = 1,
    Ranged = 2,
    Elite = 3
};

struct Enemy {
    EnemyType type = EnemyType::Basic;
    EnemyState state = EnemyState::Idle;

    float attack_cd = 2.f;
    float attack_cd_timer = 0.f;

    float attack_range = 80.f;
    float contact_damage = 10.f;
    bool death_pose_applied = false;
    float patrol_dir = 1.f;
    vec2 last_seen_player = {0.f, 0.f};
    bool has_last_seen_player = false;
    bool chasing_last_seen = false;
    int clearance_tiles = 3;
    bool ignores_head_hitstun = false;
    bool count_death = false;
};

struct Stagger {
    float meter = 0.f;
    float threshold = 50.f;
    float stunned_time = 0.f;          // remaining stunned time
    float stunned_duration = 2.f;

    bool in_stagger_stun = false;      // true if this stun came from stagger threshold
};

struct Weakpoint {
    vec2 offset = {0.f, -20.f};
    vec2 size   = {20.f, 20.f};        // AABB size
    float stagger_bonus = 50.f;
};

enum class EnemyWeakpointKind {
    Body,
    Head,
    LeftLeg,
    RightLeg
};

struct EnemyWeakpointZone {
    EnemyWeakpointKind kind = EnemyWeakpointKind::Body;
    vec2 offset = {0.f, 0.f};
    vec2 size = {20.f, 20.f};
    float max_hp = 0.f;
    float hp = 0.f;
    bool enabled = false;
    bool show_marker = false;
};

struct EliteEnemyState {
    bool kneeling = false;
    bool execution_window_open = false;
    bool reset_legs_on_recover = false;
    float kneel_duration = 0.f;
    float execution_damage = 0.f;
    vec2 standing_hitbox = {0.f, 0.f};
    vec2 kneeling_hitbox = {0.f, 0.f};
};

struct EliteWeakpoints {
    EnemyWeakpointZone head;
    EnemyWeakpointZone left_leg;
    EnemyWeakpointZone right_leg;
    float leg_damage_threshold = 0.f;
    float accumulated_leg_damage = 0.f;
};

struct EliteWeakpointMarkers {
    Entity left_marker = Entity{};
    Entity right_marker = Entity{};
};

enum class BossPhase {
    Phase1 = 1,
    Phase2 = 2,
    Phase3 = 3,
    Finalize = 4
};

enum class BossAttackId {
    None,
    Slam,
    DoubleCombo,
    LungeShove,
    TurnSweep,
    ChargeRush,
    RapidCombo,
    SummonAirTurrets
};

struct BossShieldState {
    float hp = 0.f;
    float max_hp = 0.f;
    float respawn_cooldown = 0.f;
    float respawn_timer = 0.f;
    bool active = false;
};

struct BossAttackState {
    BossAttackId active_attack = BossAttackId::None;
    BossAttackId last_attack = BossAttackId::None;
    bool charge_rush_connected = false;
};

struct BossFather {
    Entity child_core = Entity{};
    float max_hp = 0.f;
    float hp = 0.f;
    float disabled_timer = 0.f;
    float disabled_duration = 10.f;
    bool disabled = false;
    bool invulnerable_to_kill = true;
    float body_block_radius = 0.f;
    float last_attack_memory_timer = 0.f;
    float recent_behind_time = 0.f;
    float recent_dash_through_time = 0.f;
    float recent_core_pressure_time = 0.f;
    BossAttackState attack;
};

struct BossChildCore {
    Entity father = Entity{};
    float max_hp = 0.f;
    float hp = 0.f;
    float heal_per_second = 0.f;
    float exposed_window = 0.f;
    float exposed_timer = 0.f;
    bool exposed = false;
    bool terminal = false;
    BossShieldState shield;
};

struct BossFightState {
    bool active = false;
    BossPhase phase = BossPhase::Phase1;
    Entity father = Entity{};
    Entity core = Entity{};
    bool victory_pending = false;
    bool final_interaction_ready = false;
    float attack_cooldown_timer = 0.f;
};

struct BossTurret {
    Entity owner_father = Entity{};
    float lifetime = 0.f;
    float fire_interval = 0.f;
    float fire_timer = 0.f;
    bool active = false;
};

enum class BossAnimationClipId {
    Idle,
    Walk,
    Slam,
    DoubleCombo,
    LungeShove,
    TurnSweep,
    ChargeRush,
    ChargeRushImpact,
    RapidCombo,
    Disabled,
    Revive,
    CoreIdle,
    CoreShielded,
    CoreExposed,
    CoreTerminal
};

enum class BossKeyframeId {
    None,
    LoopStart,
    IdleBreath,
    StepLeft,
    StepRight,
    WindupStart,
    ArmRaisePeak,
    HitStart,
    HitEnd,
    RecoveryStart,
    FirstHitStart,
    FirstHitEnd,
    SecondWindup,
    SecondHitStart,
    SecondHitEnd,
    LungeStart,
    PushStart,
    PushEnd,
    TurnStart,
    SweepHitStart,
    SweepHitEnd,
    DashStart,
    DashEnd,
    ImpactStart,
    ImpactEnd,
    Hit1Start,
    Hit1End,
    Hit2Start,
    Hit2End,
    Hit3Start,
    Hit3End,
    Hit4Start,
    Hit4End,
    DownStart,
    DownHold,
    ReviveStart,
    RiseMid,
    ReviveEnd,
    Pulse,
    ShieldedStart,
    ShieldedPulse,
    ExposedOpen,
    WeakpointOpen,
    ExposedPulse,
    TerminalIdle,
    TerminalPulse
};

struct BossAnimationKeyframe {
    BossKeyframeId id = BossKeyframeId::None;
    float time_s = 0.f;
};

struct BossAnimationClip {
    BossAnimationClipId clip = BossAnimationClipId::Idle;
    std::vector<TEXTURE_ASSET_ID> textures;
    std::vector<BossAnimationKeyframe> keyframes;
    bool looping = false;
};

struct BossAnimationState {
    BossAnimationClipId active_clip = BossAnimationClipId::Idle;
    float clip_time_s = 0.f;
    int frame_index = 0;
    int last_keyframe_index = -1;
    bool finished = false;
    std::vector<BossKeyframeId> reached_keyframes;
    std::vector<BossKeyframeId> pending_keyframe_events;
};

struct BossHealthBar {
    Entity owner = Entity{};
    vec2 offset = {0.f, 0.f};
    vec2 size = {120.f, 12.f};
    bool fill = false;
    bool is_core = false;
};

struct BossUIElement {};

struct EnemySpawner {
    float interval = 10.f;
    float timer = 10.f;
    EnemyType type = EnemyType::Basic;
    int max_alive = 2;
    int base_max = 2;
    std::vector<Entity> alive;
};

enum class DestructibleType {
    WoodBox = 0
};

struct Destructible {
    DestructibleType type = DestructibleType::WoodBox;
};


struct Health {
    float hp = 100.f;
    float max_hp = 100.f;
};

struct Damage {
    float dmg = 10;
};

struct CombatStats {
    float base_damage = 10.f;
    float final_damage = 10.f;

    float base_max_health = 100.f;
    float final_max_health = 100.f;

    float base_reload_time_ms = 1200.f;
    float final_reload_time_ms = 1200.f;
};

// Tag + lifetime for enemy-fired projectiles
struct EnemyBullet {
    float ttl = 2.5f; // seconds
};

struct Inventory {
    std::vector<Item> items;

    //added for now 
    int capacity = 300;
};

struct Physics {
    float gravity = 1200.f;
    float max_fall_speed = 800.f;
};

// Platform/ground component - entities with this can be stood on
struct Platform {};

struct Hitbox {
    vec2 size = {60.f, 60.f};      // Width and height of collision box
    vec2 offset = {0.f, 0.f};      // Offset from entity center
};

struct PolygonHitbox {
    std::vector<vec2> local_points; // local-space convex polygon
    vec2 offset = {0.f, 0.f};
    bool enabled = true;
};

struct Input {

    // Keyboard
    bool left_pressed = false;
    bool right_pressed = false;
    bool space_pressed = false;
    bool jump_just_pressed = false;
    bool key_E_pressed = false;
    bool key_Q_pressed = false;
    bool key_F_pressed = false;
    bool key_R_pressed = false;
    bool key_shift_pressed = false;
    bool key_O_pressed = false;
    bool key_1_pressed = false;
    bool key_0_pressed = false;

    // Mouse
    bool left_clicked = false;
    bool right_clicked = false;
    bool left_down = false;
    bool right_down = false;
    vec2 mouse_screen = {0.f, 0.f};

};

struct Skill_E {
    // placeholder type
    float cooldown_ms = 3000.f;
    float remaining_cd_ms = 0.f;
    bool cast_requested = false;
};

struct Skill_Q {
    float max_charge = 100.f;
    float current_charge = 0.f;

    float cast_cost = 100.f;

    // placeholder for future effect
    bool cast_requested = false;
};

struct Dropable {
    std::pmr::map<Item, float> item_to_weight;
};

struct Interactable {
    float range = 100.f;
    bool in_range = false;
    std::string prompt_text;
};

struct EvacuationExit {
    float timer = 0.f;
    float duration = 5.f; // 10sec wait time 
    bool is_active = false;
    bool is_complete = false;
};

struct Tile {
    int gx;
    int gy;
};

struct SpriteAnimation {
    int frame = 0;
    int frame_count;

    float base_fps;
    float max_fps;
    float timer_ms = 0.f;

    float speed_for_max_fps;

    TEXTURE_ASSET_ID first_texture;

    bool playing = false;
    bool running_last_frame = false;
    bool running_transition_exit = false;
    float running_transition_ms = 0.f;
};

struct Projectile {
    int damage;
    float hitbox; //radius
};

struct SwordRainProjectile {
    float damage = 25.f;
};

struct DeathTimer {
    float timer;
};

struct UITag {

};

struct TimedDestroy {
    float ms_remaining = 120.f;
};

struct YingxuanAimParticle {
    vec2 velocity = {0.f, 0.f};
    vec2 base_scale = {10.f, 30.f};
    vec3 base_color = {1.f, 1.f, 1.f};
    float total_lifetime_ms = 500.f;
    float angular_velocity = 0.f;
};

struct ProjectileTrailEmitter {
    vec3 color = {1.f, 1.f, 1.f};
    float spawn_interval_ms = 24.f;
    float spawn_timer_ms = 0.f;
    float particle_lifetime_ms = 180.f;
    vec2 particle_scale_min = {4.f, 4.f};
    vec2 particle_scale_max = {8.f, 10.f};
};

struct ProjectileTrailParticle {
    vec2 velocity = {0.f, 0.f};
    vec2 base_scale = {6.f, 8.f};
    vec3 base_color = {1.f, 1.f, 1.f};
    float total_lifetime_ms = 180.f;
};

struct Hitstun {
    float timer_ms = 0.f;
    float duration_ms = 0.f;
    TEXTURE_ASSET_ID previous_tex;
    bool freeze_motion = true;
};

struct ExecutionDot {
    Entity enemy = Entity{};
};

struct ExecutionLaunched {
    float ms_remaining = 600.f;
};

struct EnemyPathState {
    PathResult path;          // current A* path
    int index = 0;            // current step index within path.steps
    float recalc_timer = 0.f; // time until next path recalc allowed
    int last_ground_c = 0;    // last known grounded tile column
    int last_ground_r = 0;    // last known grounded tile row
    bool has_last_ground = false; // whether last_ground_* is valid
    float last_move_dir = 0.f;    // horizontal move direction while airborne
    bool jump_in_progress = false; // set when a jump step has been initiated
    bool landing_lock = false;     // force moving toward landing tile center after landing
    int landing_c = 0;             // target landing tile column
};

enum class GAME_SCREEN_ID {
    START_SCREEN = 0,
    LOAD_SCREEN,
    BASE_SCREEN,
    PLAYING_SCREEN,
    STAGE_CLEAR_SCREEN,
    GAME_SCREEN_COUNT
};

enum class BaseTab { Character, Shop, Loadout};

enum class LoadScreenMode { NewGame, LoadGame};

struct UIComponent {
    GAME_SCREEN_ID screen_id = GAME_SCREEN_ID::START_SCREEN;
    int z_index = 0;
    bool visible = true;
};

struct UITextButton {
    std::string label;
    int button_index = 0;
    bool is_hovered = false;
    vec3 color = {0.5, 0.5, 0.5};
    float scale = 0.5;
};

struct UIText {
    std::string text;
    vec3 color = {0.5, 0.5, 0.5};
    float scale = 0.5;
};


enum class TradeType {
    BuyOnly,
    SellOnly,
    BuyAndSell
};
struct CanTrade {
    TradeType type = TradeType::BuyAndSell;
    float interact_range = 140.f;
    bool enable = true;

    std::unordered_map<ItemId, int> buy_price;
    std::unordered_map<ItemId, int> sell_price;
    std::unordered_map<ItemId, int> stock;
    bool use_stock = false;
};

enum class TradeAction {
    Buy,
    Sell,
};

struct TradeRequests {
    Entity player;
    Entity merchant;
    TradeAction action;
    ItemId item_id;
    int quantity = 1;

    Inventory* inventory_override = nullptr;
};

struct TradeResult {
    bool success = false;
    std::string reason;
};

struct Dodge
{
    bool active = false;

    float timer_ms = 0.f;
    float duration_ms = 220.f;

    float cooldown_ms = 0.f;
    float cooldown_max_ms = 600.f;

    float speed = 900.f;
    float direction = 1.f;

    float invincible_ms = 140.f;
};

struct ExecutionKnockback
{
    float velocity_x = 0.f;
    float deceleration = 2200.f;
    float ms_remaining = 180.f;
    bool use_hit_texture = true;

    bool kill_on_finish = false;

};

enum class PlayerExecutionKind
{
    EnemyExecution,
    ContainerBreak
};

struct PlayerExecution
{
    bool active = false;

    float timer_ms = 0.f;
    float duration_ms = 150.f;

    Entity target = Entity{};
    float facing = 1.f;

    PlayerExecutionKind kind = PlayerExecutionKind::EnemyExecution;
};

struct PlayerESkillCast
{
    bool active = false;

    float timer_ms = 0.f;
    float duration_ms = 400.f; 
    float frame_time_ms = 100.f;

    int frame = 0;
    float facing = 1.f;
};

struct PlayerQSkillCast
{
    bool active = false;

    float timer_ms = 0.f;
    float duration_ms = 360.f;
    float frame_time_ms = 120.f;

    int frame = 0;
    float facing = 1.f;
};

struct BackgroundTag{};

struct ParallaxBackground
{
    float x_factor = 1.f;
    float max_screen_offset_x = 0.f;
    float y_offset = 0.f;
};

struct TutorialTrigger 
{
    TEXTURE_ASSET_ID prompt_texture = TEXTURE_ASSET_ID::PLAYER_TUTORIAL_1;
    vec2 prompt_size = {480.f, 220.f};
    float prompt_y_offset = 100.f; 
};

enum class CharacterType 
{
    Prototype = 0,
    Fence = 1,
    Yingxuan = 2,
};

struct CharacterIdentity 
{
    CharacterType type = CharacterType::Prototype;
};

enum class PrecisionWeaponType
{
    Pistol = 0,
    Shotgun = 1,
    Magnum = 2
};

struct WeaponState
{
    PrecisionWeaponType current = PrecisionWeaponType::Pistol;

    // Pistol
    float pistol_damage = 10.f;

    // Shotgun
    float shotgun_pellet_damage = 6.f;
    int shotgun_pellet_count = 6;
    float shotgun_spread_radius_px = 30.f;
    int shotgun_ammo_cost = 6;
    float shotgun_knockback_speed = 320.f;
    float shotgun_knockback_ms = 180.f;
    float shotgun_knockback_deceleration = 2200.f;

    // Magnum
    float magnum_damage = 45.f;
    int magnum_ammo_cost = 10;
    float magnum_knockback_speed = 720.f;
    float magnum_knockback_ms = 260.f;
    float magnum_knockback_deceleration = 2600.f;
};

// ===== Character: YINGXUAN =====
struct YingxuanTag {};

struct TalismanResource {
    int current = 5;
    int max = 5;
    float regen_timer_ms = 0.f;
    float regen_interval_ms = 3000.f;
};

struct YingxuanMarkedTarget {
    Entity source_player;
    float timer_ms = 1500.f;
    bool dash_followup_available = false;
};

struct YingxuanStun {
    float timer_ms = 800.f;
};

struct YingxuanShield {
    bool active = false;
    Entity visual_entity = Entity{};

    float duration_ms = 1500.f;
    float remaining_ms = 0.f;

    float cooldown_ms = 5000.f;
    float cooldown_remaining_ms = 0.f;

    float max_shield_hp = 40.f;
    float current_shield_hp = 0.f;
};

struct StageClear {
    CharacterType portrait_character = CharacterType::Fence;
    int killed_enemies = 0;
    int holding_ammo = 0;
    int holding_money = 0;
    int holding_pill = 0;
    float stage_time = 0.f;
    float pollution = 0.f;
};
