#pragma once

#include "engine/common/common.hpp"
#include "engine/common/player.hpp"
#include "engine/render/render_system.hpp"
#include "game/registry.hpp"
#include "game/physics_system.hpp"
#include "game/enemy.hpp"
#include "game/crosshair_system.hpp"
#include <vector>
#include "game/evacuation_system.hpp"
#include "game/hipshot_system.hpp"
#include "game/aim_system.hpp"
#include "game/enemy_animation_system.hpp"
#include "game/precision_shot_system.hpp"
#include "game/item.hpp"
#include "game/execution_system.hpp"
#include "game/boss_system.hpp"
#include "game/boss_animation_system.hpp"
#include "game/tile_grid.hpp"
#include "game/astar_pathfinding.hpp"
#include "game/path_planning_system.hpp"
#include "game/pollution_system.hpp"
#include "game/destructible_spawn_system.hpp"
#include "game/skill_e_system.hpp"

#include "game/save_system.hpp"

#include "game/backpack_system.hpp"
#include "game/skill_q_system.hpp"
#include "game/yingxuan_skill_q_system.hpp"
#include "game/base_system.hpp"
#include "game/bgm_system.hpp"
#include "game/base_world_system.hpp"
#include "game/tutorial_system.hpp"
#include <string>

#include "talisman_system.hpp"
#include "engine/audio/audio_system.hpp"
#include "game/container_break_system.hpp"
#include "game/yingxuan_skill_e_system.hpp"
#include "game/stage_clear.hpp"

// Forward declarations
class RenderSystem;
class UISystem;


class WorldSystem
{
public:
    WorldSystem();
    ~WorldSystem();

    // Create game window
    GLFWwindow* create_window();

    // Initialize the game world
    //void init(RenderSystem* renderer);
    void init(RenderSystem* renderer, UISystem* ui_system_arg, AudioSystem* audio_arg);

    // Main update loop - returns false if game should exit
    bool step(float elapsed_ms);

    // Check if game should exit
    bool is_over() const { return glfwWindowShouldClose(window); }

    GAME_SCREEN_ID get_game_screen() const { return game_screen; }
    void set_game_screen(GAME_SCREEN_ID new_screen);

    // Input handlers
    void on_key(int key, int scancode, int action, int mods);
    void on_mouse_scroll(double xoffset, double yoffset);

    void on_mouse_button(int button, int action, int mods);
    void on_mouse_move(double xpos, double ypos);

    // Reset the world to initial state
    void restart();

    void load_level_from_file(const std::string& path);

    AimSystem aim_system;

    EnemyAnimationSystem enemy_animation_system;

    PrecisionShotSystem precision_shot_system;

    ExecutionSystem execution_system;

    BossSystem boss_system;
    BossAnimationSystem boss_animation_system;

    SkillESystem skill_e_system;
    SkillQSystem skill_q_system;
    yingxuan_skill_q_system yingxuan_q_system;
    AudioSystem* audio_system = nullptr;
    ContainerBreakSystem container_break_system;

    talisman_system talisman_sys;
    YingxuanSkillESystem yingxuan_skill_e_system;

private:
    enum class BossIntroStage {
        Inactive = 0,
        FadeIn,
        HoldCore,
        PanToPlayer,
    };

    enum class BossEndingState {
        Inactive = 0,
        AwaitingChoice,
        FadeOutExecute,
        FadeOutEvacuate,
        QuoteDisplay,
        Credits,
    };

    friend class BaseWorldSystem;
    friend class StageClearSystem;

    // Physics updates
    void clamp_to_screen();
    void update_enemy_spawners(float step_seconds);
    void update_interactions(float dt); 

    // Entity creation
    Entity createPlayer(vec2 position, CharacterType type);
    Entity createHallMerchant();
    Entity createBackground();
    Entity createBackgroundLayer(TEXTURE_ASSET_ID texture, float x_factor, vec2 scale, float y_offset = 0.f);
    Entity createPlatformTile(vec2 position);
    Entity createEnemySpawner(vec2 position, float interval, EnemyType type);
    void createGround();
    void createBackgrounds();
    void clearBackgrounds();
    void updateBackgrounds();
    vec2 compute_camera_target(vec2 focus_pos) const;
    void begin_boss_intro();
    bool update_boss_intro(float elapsed_ms);
    void set_screen_darken(float factor);
    void trigger_screen_shake(float duration_ms, float amplitude);
    vec2 get_screen_shake_offset(float elapsed_ms);
    void begin_boss_finale_choice();
    bool update_boss_ending(float elapsed_ms);
    void start_boss_ending_sequence(bool execute_branch);
    void update_boss_ending_ui();
    void clear_boss_ending_ui();
    Entity create_boss_ending_text(const std::string& text, vec2 position, float scale, vec3 color, int z_index);
    void create_boss_ending_quote_lines(const std::vector<std::string>& lines, vec2 start_pos, float scale, vec3 color, int z_index, float line_spacing);
    void hide_playing_screen_ui_for_boss_ending();

    // Collision helper
    bool check_aabb_collision(vec2 pos1, vec2 size1, vec2 pos2, vec2 size2);


    // References
    RenderSystem* renderer = nullptr;
    GLFWwindow* window = nullptr;
    EvacuationSystem evacuation_system;

    // Entities
    Entity player_entity = Entity::invalid();
    Entity background_entity = Entity::invalid();
    std::vector<Entity> background_entities;
    Entity pollution_entity = Entity::invalid();
    Entity hall_merchant_entity = Entity::invalid();
    TEXTURE_ASSET_ID current_ground_texture = TEXTURE_ASSET_ID::GROUND_1;
    PollutionSystem pollution_system;
    DestructibleSpawnSystem destructible_spawn_system;
    std::vector<Entity> platform_entities;
    TileGrid tile_grid;
    std::vector<Entity> enemy_path_debug_entities;
    bool debug_show_enemy_paths = false;
    std::vector<Entity> enemy_vision_debug_entities;
    bool debug_show_enemy_vision = false;
    PathPlanningSystem path_planning_system;

    float LEVEL_WIDTH_PX;
    float LEVEL_HEIGHT_PX;

    PhysicsSystem physics_system;
    EnemyAISystem enemy_ai_system;
    EnemyBulletSystem enemy_bullet_system;
    ItemPickupSystem item_pickup_system;

    CrosshairSystem crosshair;


    // Hipshot sys
    hipshot_system hipshot_system;

    bool game_over = false;
    Entity game_over_ui = Entity::invalid();

    bool death_fade_active = false;
    float death_fade_timer_ms = 0.f;
    static constexpr float DEATH_FADE_TOTAL_MS = 1200.f;

    float hit_flash_timer_ms = 0.f;
    float last_player_hp = -1.f;
    float execution_lock_ms = 0.f;
    vec2 camera_pos = {0.f, 0.f};
    bool camera_initialized = false;
    BossIntroStage boss_intro_stage = BossIntroStage::Inactive;
    float boss_intro_timer_ms = 0.f;
    vec2 boss_intro_pan_start = {0.f, 0.f};
    BossEndingState boss_ending_state = BossEndingState::Inactive;
    bool boss_finale_initialized = false;
    bool boss_ending_execute_branch = false;
    float boss_ending_timer_ms = 0.f;
    vec2 boss_ending_camera_lock = {0.f, 0.f};
    Entity boss_execute_prompt_text = Entity::invalid();
    Entity boss_quote_text = Entity::invalid();
    Entity boss_credits_text = Entity::invalid();
    Entity boss_final_exit = Entity::invalid();
    std::vector<Entity> boss_quote_line_entities;
    float screen_shake_timer_ms = 0.f;
    float screen_shake_duration_ms = 0.f;
    float screen_shake_amplitude = 0.f;
    vec2 screen_shake_current_offset = {0.f, 0.f};
    float yingxuan_aim_particle_spawn_ms = 0.f;

    GAME_SCREEN_ID game_screen = GAME_SCREEN_ID::START_SCREEN;
    vec2 mouse_pos = {0, 0};
    UISystem* ui_system = nullptr;

    StageClearSystem stage_clear_system;
    int stage_kill_count = 0;
    float stage_elapsed_ms = 0.f;

    void begin_stage_clear_screen();
    void confirm_stage_clear_and_return();

    // save path old
    // SaveSystem save_system {
    //     "saves/profile_save.json"
    // };

    //backpack system
    BackpackSystem backpack_system;
    int intput_block_frame = 0;
    void clear_combat_input_latches();
    void return_to_base_after_run();
    void debug_print_registry_snapshot(const std::string& tag);

    //load
    void enter_playing();
    std::string next_level_path = "data/levels/level.txt";

    SaveSystem save_system;
    int active_save_slot = -1;
    LoadScreenMode pending_mode = LoadScreenMode::NewGame;
    int pending_overwrite_slot = -1;
    bool overwrite_confirm_visible = false;
    bool start_quit_confirm_visible = false;
    bool stage_quit_confirm_visible = false;
    bool base_return_confirm_visible = false;

    static constexpr int BTN_START_QUIT_YES = 1001;
    static constexpr int BTN_START_QUIT_NO  = 1002;
    static constexpr int BTN_STAGE_QUIT_YES = 1011;
    static constexpr int BTN_STAGE_QUIT_NO  = 1012;
    static constexpr int BTN_BASE_RETURN_YES = 1021;
    static constexpr int BTN_BASE_RETURN_NO  = 1022;
    static constexpr int BTN_STAGE_CLEAR_CONTINUE = 1101;

    void draw_skill_e_cooldown();
    //base
    BaseSystem base_system;
    BgmSystem bgm_system;
    BaseWorldSystem base_world_system;

    void enter_base_screen();
    void refresh_base_ui();

    trading_system trading_sys;

    TutorialSystem tutorial_system;

    float smoothed_fps = 0.f;

    Entity createTutorialTrigger(vec2 position, TEXTURE_ASSET_ID prompt_texture);

    bool performance_debug_enabled = false;

    float perf_accumulated_time_ms = 0.f;
    int perf_accumulated_frames = 0;

    float perf_physics_ms_total = 0.f;
    float perf_path_ms_total = 0.f;
    float perf_enemy_ms_total = 0.f;
    float perf_boss_ms_total = 0.f;
    float perf_world_ms_total = 0.f;

    void debug_print_performance_snapshot();
};
