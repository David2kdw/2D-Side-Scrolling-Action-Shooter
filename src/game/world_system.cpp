#include "game/world_system.hpp"
#include "game/evacuation_system.hpp"
#include "game/item.hpp"
#include "game/astar_pathfinding.hpp"
#include "game/destructible_spawn_system.hpp"
#include "game/destructible.hpp"
#include <GLFW/glfw3.h>
#include <iostream>
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <random>

#include "game/ui_system.hpp"
#include "game/hud_system.hpp"
#include "game/save_system.hpp"
#include "game/skill_e_system.hpp"
#include "game/yingxuan_skill_e_system.hpp"

namespace {
constexpr int kBaseLogicalHeightPx = 600;

constexpr float kYingxuanAimParticleSpawnIntervalMs = 45.f;
constexpr float kYingxuanAimParticleLifetimeMinMs = 420.f;
constexpr float kYingxuanAimParticleLifetimeMaxMs = 680.f;

float rand_range(std::mt19937& rng, float min_value, float max_value)
{
    std::uniform_real_distribution<float> dist(min_value, max_value);
    return dist(rng);
}

void spawn_yingxuan_aim_particle(vec2 origin)
{
    static std::mt19937 rng(std::random_device{}());

    Entity particle = Entity();
    Motion& motion = registry.motions.emplace(particle);
    motion.position = origin + vec2(rand_range(rng, -16.f, 16.f), rand_range(rng, -8.f, 8.f));
    motion.angle = rand_range(rng, -12.f, 12.f);
    motion.scale = vec2(rand_range(rng, 6.f, 11.f), rand_range(rng, 10.f, 22.f));

    YingxuanAimParticle& aim_particle = registry.yingxuanAimParticles.emplace(particle);
    aim_particle.velocity = vec2(rand_range(rng, -16.f, 16.f), rand_range(rng, -158.f, -88.f));
    aim_particle.base_scale = motion.scale;
    const bool dark_particle = rand_range(rng, 0.f, 1.f) < 0.42f;
    aim_particle.base_color = dark_particle ? vec3(0.05f, 0.05f, 0.06f) : vec3(0.98f, 0.98f, 1.0f);
    aim_particle.total_lifetime_ms = rand_range(rng, kYingxuanAimParticleLifetimeMinMs, kYingxuanAimParticleLifetimeMaxMs);
    aim_particle.angular_velocity = rand_range(rng, -16.f, 16.f);

    TimedDestroy& td = registry.timedDestroys.emplace(particle);
    td.ms_remaining = aim_particle.total_lifetime_ms;

    registry.colors.emplace(particle) = aim_particle.base_color;
    registry.renderRequests.insert(particle, {
        TEXTURE_ASSET_ID::TEXTURE_COUNT,
        EFFECT_ASSET_ID::YINGXUAN_AIM_PARTICLE,
        GEOMETRY_BUFFER_ID::SPRITE
    });
}

void update_yingxuan_aim_particles(float elapsed_ms)
{
    const float dt = elapsed_ms / 1000.f;
    std::vector<Entity> to_remove;

    for (Entity e : registry.yingxuanAimParticles.entities) {
        if (!registry.yingxuanAimParticles.has(e) || !registry.timedDestroys.has(e) || !registry.motions.has(e)) {
            continue;
        }

        YingxuanAimParticle& particle = registry.yingxuanAimParticles.get(e);
        TimedDestroy& td = registry.timedDestroys.get(e);
        Motion& motion = registry.motions.get(e);

        td.ms_remaining -= elapsed_ms;
        if (td.ms_remaining <= 0.f) {
            to_remove.push_back(e);
            continue;
        }

        const float progress = 1.f - std::clamp(td.ms_remaining / particle.total_lifetime_ms, 0.f, 1.f);
        motion.position += particle.velocity * dt;
        motion.angle += particle.angular_velocity * dt;

        const float width_scale = 1.f - progress * 0.35f;
        const float height_scale = 1.f - progress * 0.18f;
        motion.scale = vec2(particle.base_scale.x * width_scale, particle.base_scale.y * height_scale);

        if (registry.colors.has(e)) {
            const float fade = 1.f - progress * 0.7f;
            registry.colors.get(e) = particle.base_color * fade;
        }
    }

    for (Entity e : to_remove) {
        registry.remove_all_components_of(e);
    }
}

void spawn_projectile_trail_particle(Entity source, const ProjectileTrailEmitter& emitter)
{
    static std::mt19937 rng(std::random_device{}());

    if (!registry.motions.has(source)) {
        return;
    }

    const Motion& source_motion = registry.motions.get(source);
    vec2 dir = source_motion.velocity;
    const float len = glm::length(dir);
    if (len > 1e-3f) {
        dir /= len;
    } else {
        dir = {0.f, -1.f};
    }

    const vec2 tangent = {-dir.y, dir.x};
    const vec2 scale = {
        rand_range(rng, emitter.particle_scale_min.x, emitter.particle_scale_max.x),
        rand_range(rng, emitter.particle_scale_min.y, emitter.particle_scale_max.y)
    };

    Entity particle = Entity();
    Motion& motion = registry.motions.emplace(particle);
    motion.position = source_motion.position
        - dir * rand_range(rng, 6.f, 14.f)
        + tangent * rand_range(rng, -4.f, 4.f);
    motion.velocity =
        -dir * rand_range(rng, 24.f, 52.f) +
        tangent * rand_range(rng, -22.f, 22.f);
    motion.scale = scale;
    motion.angle = rand_range(rng, -8.f, 8.f);

    ProjectileTrailParticle& trail = registry.projectileTrailParticles.emplace(particle);
    trail.velocity = motion.velocity;
    trail.base_scale = scale;
    trail.base_color = emitter.color;
    trail.total_lifetime_ms = emitter.particle_lifetime_ms;

    TimedDestroy& td = registry.timedDestroys.emplace(particle);
    td.ms_remaining = trail.total_lifetime_ms;

    registry.colors.emplace(particle) = trail.base_color;
    registry.renderRequests.insert(particle, {
        TEXTURE_ASSET_ID::TEXTURE_COUNT,
        EFFECT_ASSET_ID::PROJECTILE_PIXEL_TRAIL,
        GEOMETRY_BUFFER_ID::SPRITE
    });
}

void update_projectile_trail_particles(float elapsed_ms)
{
    const float dt = elapsed_ms / 1000.f;
    std::vector<Entity> to_remove;

    for (Entity e : registry.projectileTrailParticles.entities) {
        if (!registry.projectileTrailParticles.has(e) || !registry.timedDestroys.has(e) || !registry.motions.has(e)) {
            continue;
        }

        ProjectileTrailParticle& particle = registry.projectileTrailParticles.get(e);
        TimedDestroy& td = registry.timedDestroys.get(e);
        Motion& motion = registry.motions.get(e);

        td.ms_remaining -= elapsed_ms;
        if (td.ms_remaining <= 0.f) {
            to_remove.push_back(e);
            continue;
        }

        const float progress = 1.f - std::clamp(td.ms_remaining / particle.total_lifetime_ms, 0.f, 1.f);
        motion.position += particle.velocity * dt;
        motion.scale = particle.base_scale * (1.f - progress * 0.55f);

        if (registry.colors.has(e)) {
            registry.colors.get(e) = particle.base_color * (1.f - progress * 0.75f);
        }
    }

    for (Entity e : to_remove) {
        registry.remove_all_components_of(e);
    }
}

void update_projectile_trail_emitters(float elapsed_ms)
{
    for (Entity e : registry.projectileTrailEmitters.entities) {
        if (!registry.projectileTrailEmitters.has(e)) {
            continue;
        }

        if (!registry.motions.has(e) || !registry.projectiles.has(e)) {
            continue;
        }

        ProjectileTrailEmitter& emitter = registry.projectileTrailEmitters.get(e);
        emitter.spawn_timer_ms -= elapsed_ms;

        while (emitter.spawn_timer_ms <= 0.f) {
            spawn_projectile_trail_particle(e, emitter);
            emitter.spawn_timer_ms += emitter.spawn_interval_ms;
        }
    }
}
}

void glfw_key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    WorldSystem *world = static_cast<WorldSystem *>(glfwGetWindowUserPointer(window));
    if (world) {
        world->on_key(key, scancode, action, mods);
    }
}

static void glfw_mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    WorldSystem* world = static_cast<WorldSystem*>(glfwGetWindowUserPointer(window));
    if (world) world->on_mouse_button(button, action, mods);
}

static void glfw_cursor_pos_callback(GLFWwindow* window, double xpos, double ypos) {
    WorldSystem* world = static_cast<WorldSystem*>(glfwGetWindowUserPointer(window));
    if (world) world->on_mouse_move(xpos, ypos);
}

static void glfw_scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    WorldSystem* world = static_cast<WorldSystem*>(glfwGetWindowUserPointer(window));
    if (world) world->on_mouse_scroll(xoffset, yoffset);
}


WorldSystem::WorldSystem() {
}

WorldSystem::~WorldSystem() {
}


// Window Creation

GLFWwindow *WorldSystem::create_window() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return nullptr;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);

    GLFWmonitor* primary_monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* video_mode = primary_monitor ? glfwGetVideoMode(primary_monitor) : nullptr;

    if (video_mode) {
        SCREEN_WIDTH_PX = video_mode->width;
        SCREEN_HEIGHT_PX = video_mode->height;

        glfwWindowHint(GLFW_RED_BITS, video_mode->redBits);
        glfwWindowHint(GLFW_GREEN_BITS, video_mode->greenBits);
        glfwWindowHint(GLFW_BLUE_BITS, video_mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, video_mode->refreshRate);
    } else {
        SCREEN_WIDTH_PX = WINDOW_WIDTH_PX;
        SCREEN_HEIGHT_PX = WINDOW_HEIGHT_PX;
    }

    WINDOW_HEIGHT_PX = kBaseLogicalHeightPx;
    WINDOW_WIDTH_PX = std::max(1, (int) std::lround(
        (double) WINDOW_HEIGHT_PX * (double) SCREEN_WIDTH_PX / (double) SCREEN_HEIGHT_PX));
    GROUND_Y = WINDOW_HEIGHT_PX - 60.0f;

    window = glfwCreateWindow(
        SCREEN_WIDTH_PX,
        SCREEN_HEIGHT_PX,
        "Game",
        primary_monitor,
        nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return nullptr;
    }


    glfwSetWindowUserPointer(window, this);
    glfwSetKeyCallback(window, glfw_key_callback);

    glfwSetMouseButtonCallback(window, glfw_mouse_button_callback);
    glfwSetCursorPosCallback(window, glfw_cursor_pos_callback);
    glfwSetScrollCallback(window, glfw_scroll_callback);

    return window;
}
Entity WorldSystem::createBackground() {
    return createBackgroundLayer(
        TEXTURE_ASSET_ID::BACKGROUND_OUTSIDE,
        1.f,
        vec2((float)WINDOW_WIDTH_PX, (float)WINDOW_HEIGHT_PX),
        0.f);
}

Entity WorldSystem::createBackgroundLayer(TEXTURE_ASSET_ID texture, float x_factor, vec2 scale, float y_offset) {
    Entity background = Entity();

    Motion& motion = registry.motions.emplace(background);
    motion.position = vec2(WINDOW_WIDTH_PX * 0.5f, WINDOW_HEIGHT_PX * 0.5f);
    motion.scale = scale;
    motion.angle = 0.f;

    registry.renderRequests.insert(background, {
        texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    registry.backgroundTags.emplace(background);
    ParallaxBackground& parallax = registry.parallaxBackgrounds.emplace(background);
    parallax.x_factor = x_factor;
    parallax.max_screen_offset_x = std::max(0.f, (scale.x - WINDOW_WIDTH_PX) * 0.5f);
    parallax.y_offset = y_offset;
    return background;
}

void WorldSystem::createBackgrounds() {
    clearBackgrounds();

    const vec2 far_scale = {WINDOW_WIDTH_PX * 1.25f, (float)WINDOW_HEIGHT_PX};
    const vec2 middle_scale = {WINDOW_WIDTH_PX * 1.5f, (float)WINDOW_HEIGHT_PX};
    const vec2 close_scale = {WINDOW_WIDTH_PX * 1.8f, (float)WINDOW_HEIGHT_PX};

    background_entities.push_back(createBackgroundLayer(TEXTURE_ASSET_ID::BACKGROUND_SCENE1_FAR, 0.35f, far_scale, 0.f));
    background_entities.push_back(createBackgroundLayer(TEXTURE_ASSET_ID::BACKGROUND_SCENE1_MIDDLE, 0.6f, middle_scale, 0.f));
    background_entities.push_back(createBackgroundLayer(TEXTURE_ASSET_ID::BACKGROUND_SCENE1_CLOSE, 0.9f, close_scale, 100.f));
    background_entity = background_entities.empty() ? Entity::invalid() : background_entities.front();
}

void WorldSystem::clearBackgrounds() {
    for (Entity background : background_entities) {
        if (registry.backgroundTags.has(background) || registry.renderRequests.has(background) || registry.motions.has(background)) {
            registry.remove_all_components_of(background);
        }
    }
    background_entities.clear();

    if (background_entity.is_valid() &&
        (registry.backgroundTags.has(background_entity) || registry.renderRequests.has(background_entity) || registry.motions.has(background_entity))) {
        registry.remove_all_components_of(background_entity);
    }
    background_entity = Entity::invalid();
}

void WorldSystem::updateBackgrounds() {
    const float screen_center_x = WINDOW_WIDTH_PX * 0.5f;
    const float screen_center_y = WINDOW_HEIGHT_PX * 0.5f;

    if (background_entities.empty()) {
        if (background_entity.is_valid() && registry.motions.has(background_entity)) {
            Motion& motion = registry.motions.get(background_entity);
            motion.position.x = camera_pos.x + screen_center_x;
            motion.position.y = camera_pos.y + screen_center_y;
        }
        return;
    }

    for (Entity background : background_entities) {
        if (!registry.motions.has(background) || !registry.parallaxBackgrounds.has(background)) {
            continue;
        }

        Motion& motion = registry.motions.get(background);
        const ParallaxBackground& parallax = registry.parallaxBackgrounds.get(background);
        const float max_camera_x = std::max(0.f, LEVEL_WIDTH_PX - (float)WINDOW_WIDTH_PX);
        const float progress_x = (max_camera_x > 0.f) ? std::clamp(camera_pos.x / max_camera_x, 0.f, 1.f) : 0.5f;
        const float travel_x = parallax.max_screen_offset_x * std::clamp(parallax.x_factor, 0.f, 1.f);
        const float screen_offset_x = (1.f - progress_x * 2.f) * travel_x;

        motion.position.x = camera_pos.x + screen_center_x + screen_offset_x;
        motion.position.y = camera_pos.y + screen_center_y + parallax.y_offset;
    }
}

vec2 WorldSystem::compute_camera_target(vec2 focus_pos) const
{
    float cam_x = focus_pos.x - WINDOW_WIDTH_PX * 0.5f;
    float cam_y = focus_pos.y - WINDOW_HEIGHT_PX * 0.5f;
    cam_x = std::clamp(cam_x, 0.f, std::max(0.f, LEVEL_WIDTH_PX - (float)WINDOW_WIDTH_PX));
    cam_y = std::clamp(cam_y, 0.f, std::max(0.f, LEVEL_HEIGHT_PX - (float)WINDOW_HEIGHT_PX));
    return {cam_x, cam_y};
}

void WorldSystem::trigger_screen_shake(float duration_ms, float amplitude)
{
    if (duration_ms <= 0.f || amplitude <= 0.f) {
        return;
    }

    screen_shake_duration_ms = std::max(screen_shake_duration_ms, duration_ms);
    screen_shake_timer_ms = std::max(screen_shake_timer_ms, duration_ms);
    screen_shake_amplitude = std::max(screen_shake_amplitude, amplitude);
}

vec2 WorldSystem::get_screen_shake_offset(float elapsed_ms)
{
    if (screen_shake_timer_ms <= 0.f || screen_shake_duration_ms <= 0.f || screen_shake_amplitude <= 0.f) {
        screen_shake_timer_ms = 0.f;
        screen_shake_duration_ms = 0.f;
        screen_shake_amplitude = 0.f;
        screen_shake_current_offset = {0.f, 0.f};
        return {0.f, 0.f};
    }

    screen_shake_timer_ms = std::max(0.f, screen_shake_timer_ms - std::max(0.f, elapsed_ms));
    const float t = screen_shake_timer_ms / screen_shake_duration_ms;
    const float strength = screen_shake_amplitude * std::clamp(t, 0.f, 1.f);

    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> dist(-strength, strength);
    screen_shake_current_offset = {dist(rng), dist(rng)};

    if (screen_shake_timer_ms <= 0.f) {
        screen_shake_duration_ms = 0.f;
        screen_shake_amplitude = 0.f;
    }

    return screen_shake_current_offset;
}

Entity WorldSystem::create_boss_ending_text(const std::string& text, vec2 position, float scale, vec3 color, int z_index)
{
    Entity e = Entity();
    Motion& motion = registry.motions.emplace(e);
    motion.position = position;
    motion.scale = {1.f, 1.f};

    UIComponent& ui = registry.uiComponents.emplace(e);
    ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
    ui.z_index = z_index;
    ui.visible = true;

    UIText& label = registry.uiTexts.emplace(e);
    label.text = text;
    label.scale = scale;
    label.color = color;

    return e;
}

void WorldSystem::create_boss_ending_quote_lines(
    const std::vector<std::string>& lines,
    vec2 start_pos,
    float scale,
    vec3 color,
    int z_index,
    float line_spacing)
{
    for (Entity e : boss_quote_line_entities) {
        if (e.is_valid() && (registry.uiComponents.has(e) || registry.uiTexts.has(e) || registry.motions.has(e))) {
            registry.remove_all_components_of(e);
        }
    }
    boss_quote_line_entities.clear();

    for (size_t i = 0; i < lines.size(); ++i) {
        Entity line = create_boss_ending_text(
            lines[i],
            {start_pos.x, start_pos.y + line_spacing * (float)i},
            scale,
            color,
            z_index);
        boss_quote_line_entities.push_back(line);
    }
}

void WorldSystem::hide_playing_screen_ui_for_boss_ending()
{
    HUDSystem::set_enabled(false);

    for (Entity e : registry.uiComponents.entities) {
        if (!registry.uiComponents.has(e)) {
            continue;
        }
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id != GAME_SCREEN_ID::PLAYING_SCREEN) {
            continue;
        }
        if (e == boss_quote_text || e == boss_credits_text) {
            continue;
        }
        bool is_quote_line = false;
        for (Entity line : boss_quote_line_entities) {
            if (e == line) {
                is_quote_line = true;
                break;
            }
        }
        if (is_quote_line) {
            continue;
        }
        ui.visible = false;
    }

    for (Entity e : registry.bossUIElements.entities) {
        if (!registry.uiComponents.has(e)) {
            continue;
        }
        if (e == boss_quote_text || e == boss_credits_text) {
            continue;
        }
        bool is_quote_line = false;
        for (Entity line : boss_quote_line_entities) {
            if (e == line) {
                is_quote_line = true;
                break;
            }
        }
        if (is_quote_line) {
            continue;
        }
        registry.uiComponents.get(e).visible = false;
    }

    if (boss_final_exit.is_valid() && registry.interactable.has(boss_final_exit)) {
        registry.interactable.get(boss_final_exit).in_range = false;
    }
}

void WorldSystem::clear_boss_ending_ui()
{
    HUDSystem::set_enabled(true);

    for (Entity e : {boss_execute_prompt_text, boss_quote_text, boss_credits_text}) {
        if (e.is_valid() && (registry.uiComponents.has(e) || registry.uiTexts.has(e) || registry.motions.has(e))) {
            registry.remove_all_components_of(e);
        }
    }
    for (Entity e : boss_quote_line_entities) {
        if (e.is_valid() && (registry.uiComponents.has(e) || registry.uiTexts.has(e) || registry.motions.has(e))) {
            registry.remove_all_components_of(e);
        }
    }
    boss_quote_line_entities.clear();
    boss_execute_prompt_text = Entity::invalid();
    boss_quote_text = Entity::invalid();
    boss_credits_text = Entity::invalid();
}

void WorldSystem::begin_boss_finale_choice()
{
    if (boss_finale_initialized) {
        return;
    }

    HUDSystem::set_enabled(true);
    boss_finale_initialized = true;
    boss_ending_state = BossEndingState::AwaitingChoice;
    boss_ending_execute_branch = false;
    boss_ending_timer_ms = 0.f;
    clear_boss_ending_ui();

    Entity core = boss_system.get_active_core();
    if (!registry.motions.has(player_entity) || !registry.motions.has(core)) {
        return;
    }

    if (core.is_valid() && registry.motions.has(core)) {
        boss_execute_prompt_text = create_boss_ending_text(
            "Attack to End",
            {0.f, 0.f},
            0.55f,
            {0.95f, 0.2f, 0.2f},
            20);
    }

    const Motion& core_motion = registry.motions.get(core);
    if (!boss_final_exit.is_valid() || !registry.evacuationExit.has(boss_final_exit)) {
        boss_final_exit = evacuation_system.createEvacuationExit(core_motion.position + vec2(260.f, 30.f));
    }
}

void WorldSystem::start_boss_ending_sequence(bool execute_branch)
{
    boss_ending_execute_branch = execute_branch;
    boss_ending_state = execute_branch ? BossEndingState::FadeOutExecute : BossEndingState::FadeOutEvacuate;
    boss_ending_timer_ms = 2500.f;
    clear_combat_input_latches();
    intput_block_frame = 1;
    boss_ending_camera_lock = camera_pos;

    if (boss_execute_prompt_text.is_valid() && registry.uiComponents.has(boss_execute_prompt_text)) {
        registry.uiComponents.get(boss_execute_prompt_text).visible = false;
    }

    if (boss_quote_text.is_valid() && registry.uiComponents.has(boss_quote_text)) {
        registry.uiComponents.get(boss_quote_text).visible = false;
    }
    if (boss_credits_text.is_valid() && registry.uiComponents.has(boss_credits_text)) {
        registry.uiComponents.get(boss_credits_text).visible = false;
    }
}

void WorldSystem::update_boss_ending_ui()
{
    if (boss_ending_state != BossEndingState::AwaitingChoice) {
        if (boss_execute_prompt_text.is_valid() && registry.uiComponents.has(boss_execute_prompt_text)) {
            registry.uiComponents.get(boss_execute_prompt_text).visible = false;
        }
        return;
    }

    Entity core = boss_system.get_active_core();
    if (!core.is_valid() || !registry.motions.has(core) || !boss_execute_prompt_text.is_valid()) {
        return;
    }

    Motion& text_motion = registry.motions.get(boss_execute_prompt_text);
    UIComponent& ui = registry.uiComponents.get(boss_execute_prompt_text);
    ui.visible = true;

    const float scale = registry.uiTexts.get(boss_execute_prompt_text).scale;
    const std::string& text = registry.uiTexts.get(boss_execute_prompt_text).text;
    const float text_w = (float)text.size() * 15.f * scale;

    const Motion& core_motion = registry.motions.get(core);
    text_motion.position = {
        core_motion.position.x - camera_pos.x - text_w * 0.5f,
        core_motion.position.y - camera_pos.y - 120.f
    };
}

bool WorldSystem::update_boss_ending(float elapsed_ms)
{
    BossFightState* fight = nullptr;
    for (Entity fight_entity : registry.bossFightStates.entities) {
        if (registry.bossFightStates.has(fight_entity)) {
            fight = &registry.bossFightStates.get(fight_entity);
            break;
        }
    }

    if (fight != nullptr && fight->active && fight->phase == BossPhase::Finalize && fight->final_interaction_ready) {
        begin_boss_finale_choice();
    }

    update_boss_ending_ui();

    if (boss_ending_state == BossEndingState::Inactive || boss_ending_state == BossEndingState::AwaitingChoice) {
        if (boss_ending_state == BossEndingState::AwaitingChoice) {
            if (boss_system.consume_final_execute_request()) {
                start_boss_ending_sequence(true);
                return true;
            }
        }
        return false;
    }

    boss_ending_timer_ms = std::max(0.f, boss_ending_timer_ms - elapsed_ms);

    if (registry.motions.has(player_entity)) {
        registry.motions.get(player_entity).velocity = {0.f, 0.f};
    }
    Entity father = boss_system.get_active_father();
    Entity core = boss_system.get_active_core();
    if (father.is_valid() && registry.motions.has(father)) {
        registry.motions.get(father).velocity = {0.f, 0.f};
    }
    if (core.is_valid() && registry.motions.has(core)) {
        registry.motions.get(core).velocity = {0.f, 0.f};
    }

    camera_pos = boss_ending_camera_lock;

    switch (boss_ending_state) {
    case BossEndingState::FadeOutExecute:
    case BossEndingState::FadeOutEvacuate: {
        const float total_ms = 2500.f;
        const float t = 1.f - boss_ending_timer_ms / total_ms;
        set_screen_darken(std::clamp(t, 0.f, 1.f));
        if (!registry.screenStates.entities.empty()) {
            Entity screen = registry.screenStates.entities[0];
            if (registry.screenStates.has(screen)) {
                registry.screenStates.get(screen).vignette_factor =
                    (boss_ending_state == BossEndingState::FadeOutExecute) ? std::clamp(t, 0.f, 1.f) : 0.f;
            }
        }
        if (boss_ending_timer_ms <= 0.f) {
            hide_playing_screen_ui_for_boss_ending();
            if (boss_ending_execute_branch) {
                create_boss_ending_quote_lines(
                    {
                        "Just as pure oxygen is harmful to living things,",
                        "naked truth can also drive people to mental collapse.",
                        "",
                        "Oxygen only becomes air when mixed with",
                        "five times as much nitrogen.",
                        "",
                        "By the same token, only by breathing in",
                        "the exceedingly rare truth diluted by lies",
                        "can human beings maintain a healthy mind."
                    },
                    {42.f, WINDOW_HEIGHT_PX * 0.28f},
                    0.24f,
                    {1.f, 1.f, 1.f},
                    30,
                    28.f);
            } else {
                create_boss_ending_quote_lines(
                    {
                        "With his radiant smile,",
                        "I found the courage to go on living",
                        "and face each new day."
                    },
                    {160.f, WINDOW_HEIGHT_PX * 0.40f},
                    0.38f,
                    {1.f, 1.f, 1.f},
                    30,
                    34.f);
            }
            boss_ending_state = BossEndingState::QuoteDisplay;
            boss_ending_timer_ms = 10000.f;
        }
        break;
    }
    case BossEndingState::QuoteDisplay:
        hide_playing_screen_ui_for_boss_ending();
        set_screen_darken(1.f);
        if (!registry.screenStates.entities.empty()) {
            Entity screen = registry.screenStates.entities[0];
            if (registry.screenStates.has(screen)) {
                registry.screenStates.get(screen).vignette_factor = boss_ending_execute_branch ? 1.f : 0.f;
            }
        }
        if (boss_ending_timer_ms <= 0.f) {
            hide_playing_screen_ui_for_boss_ending();
            if (boss_quote_text.is_valid() && registry.uiComponents.has(boss_quote_text)) {
                registry.uiComponents.get(boss_quote_text).visible = false;
            }
            for (Entity e : boss_quote_line_entities) {
                if (registry.uiComponents.has(e)) {
                    registry.remove_all_components_of(e);
                }
            }
            boss_quote_line_entities.clear();

            create_boss_ending_quote_lines(
                {
                    "The Reincarnation",
                    "Zheng Xu",
                    "Luocheng Shi",
                    "Zekai Yu",
                    "Muzhi Li"
                },
                {WINDOW_WIDTH_PX * 0.5f - 140.f, WINDOW_HEIGHT_PX * 0.34f},
                0.52f,
                {1.f, 1.f, 1.f},
                31,
                48.f);

            boss_ending_state = BossEndingState::Credits;
            boss_ending_timer_ms = 6000.f;
        }
        break;
    case BossEndingState::Credits:
        hide_playing_screen_ui_for_boss_ending();
        set_screen_darken(1.f);
        if (!registry.screenStates.entities.empty()) {
            Entity screen = registry.screenStates.entities[0];
            if (registry.screenStates.has(screen)) {
                registry.screenStates.get(screen).vignette_factor = 0.f;
            }
        }
        if (boss_ending_timer_ms <= 0.f) {
            clear_boss_ending_ui();
            boss_ending_state = BossEndingState::Inactive;
            boss_finale_initialized = false;
            boss_ending_execute_branch = false;
            set_game_screen(GAME_SCREEN_ID::START_SCREEN);
            return true;
        }
        break;
    case BossEndingState::Inactive:
    case BossEndingState::AwaitingChoice:
    default:
        break;
    }

    renderer->set_camera(camera_pos + get_screen_shake_offset(elapsed_ms));
    updateBackgrounds();
    return true;
}

void WorldSystem::set_screen_darken(float factor)
{
    if (registry.screenStates.entities.empty()) {
        return;
    }

    Entity screen = registry.screenStates.entities[0];
    if (!registry.screenStates.has(screen)) {
        return;
    }

    registry.screenStates.get(screen).darken_screen_factor = std::clamp(factor, 0.f, 1.f);
}

void WorldSystem::begin_boss_intro()
{
    boss_intro_stage = BossIntroStage::Inactive;
    boss_intro_timer_ms = 0.f;
    boss_intro_pan_start = {0.f, 0.f};

    Entity core = boss_system.get_active_core();
    if (core == Entity{} || !registry.motions.has(core)) {
        set_screen_darken(0.f);
        return;
    }

    boss_intro_stage = BossIntroStage::FadeIn;
    boss_intro_timer_ms = 350.f;
    camera_initialized = true;
    camera_pos = compute_camera_target(registry.motions.get(core).position);
    boss_intro_pan_start = camera_pos;
    set_screen_darken(1.f);
    clear_combat_input_latches();
    intput_block_frame = 1;
}

bool WorldSystem::update_boss_intro(float elapsed_ms)
{
    if (boss_intro_stage == BossIntroStage::Inactive) {
        return false;
    }

    const float dt_ms = std::max(0.f, elapsed_ms);
    Entity core = boss_system.get_active_core();
    if (!registry.motions.has(player_entity) || core == Entity{} || !registry.motions.has(core)) {
        boss_intro_stage = BossIntroStage::Inactive;
        set_screen_darken(0.f);
        return false;
    }

    Motion& player_motion = registry.motions.get(player_entity);
    player_motion.velocity = {0.f, 0.f};

    Entity father = boss_system.get_active_father();
    if (father != Entity{} && registry.motions.has(father)) {
        registry.motions.get(father).velocity = {0.f, 0.f};
    }
    if (registry.motions.has(core)) {
        registry.motions.get(core).velocity = {0.f, 0.f};
    }

    const vec2 core_cam = compute_camera_target(registry.motions.get(core).position);
    const vec2 player_cam = compute_camera_target(player_motion.position);

    boss_intro_timer_ms = std::max(0.f, boss_intro_timer_ms - dt_ms);

    switch (boss_intro_stage) {
    case BossIntroStage::FadeIn: {
        const float fade_total_ms = 350.f;
        const float t = 1.f - (boss_intro_timer_ms / fade_total_ms);
        camera_pos = core_cam;
        set_screen_darken(1.f - std::clamp(t, 0.f, 1.f));
        if (boss_intro_timer_ms <= 0.f) {
            boss_intro_stage = BossIntroStage::HoldCore;
            boss_intro_timer_ms = 2000.f;
            set_screen_darken(0.f);
        }
        break;
    }
    case BossIntroStage::HoldCore:
        camera_pos = core_cam;
        set_screen_darken(0.f);
        if (boss_intro_timer_ms <= 0.f) {
            boss_intro_stage = BossIntroStage::PanToPlayer;
            boss_intro_timer_ms = 1000.f;
            boss_intro_pan_start = camera_pos;
        }
        break;
    case BossIntroStage::PanToPlayer: {
        const float pan_total_ms = 1000.f;
        const float t = 1.f - (boss_intro_timer_ms / pan_total_ms);
        camera_pos = boss_intro_pan_start + (player_cam - boss_intro_pan_start) * std::clamp(t, 0.f, 1.f);
        set_screen_darken(0.f);
        if (boss_intro_timer_ms <= 0.f) {
            boss_intro_stage = BossIntroStage::Inactive;
            camera_pos = player_cam;
            clear_combat_input_latches();
            intput_block_frame = 1;
        }
        break;
    }
    case BossIntroStage::Inactive:
    default:
        return false;
    }

    renderer->set_camera(camera_pos + get_screen_shake_offset(elapsed_ms));
    updateBackgrounds();
    return boss_intro_stage != BossIntroStage::Inactive;
}

Entity WorldSystem::createHallMerchant() {
    Entity merchant = Entity();
    CanTrade& trade = registry.canTrade.emplace(merchant);
    trade.enable = true;
    trade.type = TradeType::BuyAndSell;
    trade.use_stock = false;

    trade.buy_price[ItemId::Ammo] = 2;
    trade.sell_price[ItemId::Ammo] = 1;
    trade.buy_price[ItemId::Pill] = 30;
    trade.sell_price[ItemId::Pill] = 15;
    trade.buy_price[ItemId::HomewardBone] = 50;
    trade.sell_price[ItemId::HomewardBone] = 25;

    for (int id_value = 0; id_value < static_cast<int>(ItemId::ITEM_COUNT); ++id_value) {
        const ItemId item_id = static_cast<ItemId>(id_value);
        if (!is_valid_item_id(item_id)) {
            continue;
        }

        const ItemDefinition& def = get_item_definition(item_id);
        if (def.equippable_in_skill_list) {
            trade.buy_price[item_id] = 100;
        }
    }

    return merchant;
}

Entity WorldSystem::createPlayer(vec2 position, CharacterType type) {
    Entity entity = Entity();
    CharacterType ctype = type;

    Player &player = registry.players.emplace(entity);
    registry.characterIdentities.emplace(entity).type = type;

    // shared components
    Motion &motion = registry.motions.emplace(entity);
    Physics &physics = registry.physics.emplace(entity);
    Input &input = registry.inputs.emplace(entity);
    Hitbox &hitbox = registry.hitbox.emplace(entity);
    PolygonHitbox &poly = registry.polygonHitboxes.emplace(entity);
    Health &health = registry.health.emplace(entity);
    Inventory &inventory = registry.inventory.emplace(entity);
    Damage &damage = registry.damage.emplace(entity);
    CombatStats &combat_stats = registry.combatStats.emplace(entity);

    inventory.items.push_back(Item{ItemId::Ammo, 120});

    Skill_E &skill_e = registry.skill_e.emplace(entity);
    skill_e.cooldown_ms = 3000.f;
    skill_e.remaining_cd_ms = 0.f;

    Skill_Q &skill_q = registry.skill_q.emplace(entity);
    skill_q.max_charge = 100.f;
    skill_q.current_charge = 0.f;
    skill_q.cast_cost = 100.f;
    skill_q.cast_requested = false;

    player.magic_capacity = MAGIC_CAPACITY_PROTOTYPE;
    player.current_magic = 0;
    player.reload_cd = 0.f;
    player.shoot_cd = 0.f;
    motion.move_speed = PLAYER_SPEED;
    motion.jump_force = PLAYER_JUMP_FORCE;
    motion.position = position;
    motion.scale = get_character_base_scale(ctype, CharacterAnimState::Standing);
    physics.gravity = GRAVITY;
    hitbox.size = vec2(HITBOX_SCALE_X_PROTOTYPE, HITBOX_SCALE_Y_PROTOTYPE);

    poly.local_points = {
        {-18.f, -42.f},
        { 18.f, -42.f},
        { 28.f, -10.f},
        { 20.f,  40.f},
        {-20.f,  40.f},
        {-28.f, -10.f}
    };
    poly.offset = {0.f, 12.f};
    poly.enabled = true;

    Dodge &dodge = registry.dodges.emplace(entity);
    dodge.duration_ms = DODGE_DURATION_MS;
    dodge.cooldown_max_ms = DODGE_COOLDOWN;
    dodge.speed = DODGE_SPEED;
    dodge.invincible_ms = DODGE_INVINCIBLE_MS;

    registry.playerExecutions.emplace(entity);
    registry.playerESkillCasts.emplace(entity);
    registry.playerQSkillCasts.emplace(entity);

    WeaponState &ws = registry.weaponStates.emplace(entity);
    ws.current = PrecisionWeaponType::Pistol;

    if (ctype == CharacterType::Fence) {
        ws.pistol_damage = 20.f;

        ws.shotgun_pellet_damage = 15.f;
        ws.shotgun_pellet_count = 3;
        ws.shotgun_spread_radius_px = 30.f;
        ws.shotgun_ammo_cost = 6;
        ws.shotgun_knockback_speed = 320.f;
        ws.shotgun_knockback_ms = 180.f;
        ws.shotgun_knockback_deceleration = 2200.f;

        ws.magnum_damage = 100.f;
        ws.magnum_ammo_cost = 5;
        ws.magnum_knockback_speed = 720.f;
        ws.magnum_knockback_ms = 260.f;
        ws.magnum_knockback_deceleration = 2600.f;

        damage.dmg = 10.f;
    }
    else if (ctype == CharacterType::Yingxuan) {

        TalismanResource& talisman = registry.talismanResources.emplace(entity);
        talisman.current = 5;
        talisman.max = 5;
        talisman.regen_timer_ms = 0.f;
        talisman.regen_interval_ms = 3000.f;

        YingxuanShield& shield = registry.yingxuanShields.emplace(entity);
        shield.active = false;
        shield.remaining_ms = 0.f;
        shield.cooldown_remaining_ms = 0.f;

        ws.pistol_damage = 20.f;

        ws.shotgun_pellet_damage = 0.f;
        ws.shotgun_pellet_count = 0;
        ws.shotgun_spread_radius_px = 0.f;
        ws.shotgun_ammo_cost = 0;
        ws.shotgun_knockback_speed = 0.f;
        ws.shotgun_knockback_ms = 0.f;
        ws.shotgun_knockback_deceleration = 0.f;

        ws.magnum_damage = 0.f;
        ws.magnum_ammo_cost = 0;
        ws.magnum_knockback_speed = 0.f;
        ws.magnum_knockback_ms = 0.f;
        ws.magnum_knockback_deceleration = 0.f;

        damage.dmg = 20.f;

        registry.yingxuanTags.emplace(entity);
    }

    health.hp = PLAYER_INIT_HEALTH;
    health.max_hp = PLAYER_INIT_HEALTH;

    combat_stats.base_damage = damage.dmg;
    combat_stats.final_damage = damage.dmg;

    combat_stats.base_max_health = PLAYER_INIT_HEALTH;
    combat_stats.final_max_health = PLAYER_INIT_HEALTH;

    combat_stats.base_reload_time_ms = RELOAD_CD_PROTOTYPE;
    combat_stats.final_reload_time_ms = RELOAD_CD_PROTOTYPE;

    registry.renderRequests.insert(entity, {
        get_character_texture(ctype, CharacterAnimState::Standing),
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    registry.skillItemInventories.emplace(entity);

    recompute_player_stats(entity);
    return entity;
}

namespace {
Entity create_game_over_ui()
{
    Entity ui = Entity();

    Motion& motion = registry.motions.emplace(ui);
    motion.position = vec2(WINDOW_WIDTH_PX * 0.5f, WINDOW_HEIGHT_PX * 0.5f);
    motion.scale = vec2(1000.f, 200.f);

    registry.renderRequests.insert(ui, {
        TEXTURE_ASSET_ID::UI_GAMEOVER,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    UIComponent& comp = registry.uiComponents.emplace(ui);
    comp.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
    comp.z_index = 50;
    comp.visible = true;

    return ui;
}

Entity create_yingxuan_shield_fx()
{
    Entity fx = Entity();

    Motion& motion = registry.motions.emplace(fx);
    motion.position = {0.f, 0.f};
    motion.scale = {120.f, 120.f};
    motion.angle = 0.f;

    registry.renderRequests.insert(fx, {
        TEXTURE_ASSET_ID::YINGXUAN_SHIELD_EFFECT,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    return fx;
}
}

Entity WorldSystem::createPlatformTile(vec2 position) {
    Entity entity = Entity();

    Platform &platform = registry.platforms.emplace(entity);
    Hitbox &collider = registry.hitbox.emplace(entity);
    Motion &motion = registry.motions.emplace(entity);

    collider.size = vec2(PLATFORM_TILE_SIZE, PLATFORM_TILE_SIZE);
    motion.position = position;
    motion.scale = vec2(PLATFORM_TILE_SIZE, PLATFORM_TILE_SIZE);

    registry.renderRequests.insert(entity, {
                                       current_ground_texture,
                                       EFFECT_ASSET_ID::TEXTURED,
                                       GEOMETRY_BUFFER_ID::SPRITE
                                   });

    return entity;
}

Entity WorldSystem::createEnemySpawner(vec2 position, float interval, EnemyType type) {
    Entity entity = Entity();

    EnemySpawner &spawner = registry.enemy_spawners.emplace(entity);
    Motion &motion = registry.motions.emplace(entity);

    spawner.interval = interval;
    spawner.timer = interval;
    spawner.type = type;
    spawner.base_max = 2;
    spawner.max_alive = spawner.base_max;
    spawner.alive.clear();
    motion.position = position;

    return entity;
}

void WorldSystem::createGround() {

    float tile_size = PLATFORM_TILE_SIZE;

    int num_tiles = (int) ceil((float) LEVEL_WIDTH_PX / tile_size);
    float ground_y = LEVEL_HEIGHT_PX - tile_size / 2.f;

    for (int i = 0; i < num_tiles; i++) {
        float tile_x = tile_size / 2.f + i * tile_size;
        Entity tile = createPlatformTile(vec2(tile_x, ground_y));
        platform_entities.push_back(tile);
    }

    std::cout << "Created ground with " << num_tiles << " tiles" << std::endl;

    // TEST PLATFORM
    float tile = PLATFORM_TILE_SIZE;
    float y = LEVEL_HEIGHT_PX - 120.f;
    float x0 = 400.f;

    for (int i = 0; i < 5; i++) {
        createPlatformTile(vec2(x0 + i * tile, y));
    }
}

void WorldSystem::init(RenderSystem *renderer_arg, UISystem *ui_system_arg, AudioSystem *audio_arg) {
    this->renderer = renderer_arg;
    this->ui_system = ui_system_arg;
    this->audio_system = audio_arg;

    bgm_system.init(audio_arg);
    base_world_system.init(renderer_arg);
    stage_clear_system.init(ui_system_arg, audio_arg);

    backpack_system.init(window);

    precision_shot_system.set_audio(audio_arg);
    execution_system.set_audio(audio_arg);
    skill_e_system.set_audio(audio_arg);
    skill_q_system.set_audio(audio_arg);
    yingxuan_q_system.set_audio(audio_arg);
    item_pickup_system.set_audio(audio_arg);
    physics_system.set_audio(audio_arg);
    container_break_system.set_audio(audio_arg);
    physics_system.set_boss_system(&boss_system);
    precision_shot_system.set_boss_system(&boss_system);

    game_screen = GAME_SCREEN_ID::START_SCREEN;
    ui_system->switch_screen_ui(game_screen, GAME_SCREEN_ID::START_SCREEN);
    bgm_system.sync_for_screen(game_screen, tutorial_system.is_tutorial(), next_level_path);

    // load later
    // crosshair.init(window, {60.f, 60.f}, TEXTURE_ASSET_ID::CROSSHAIR_GREEN);
    // aim_system.init(&crosshair);
    // precision_shot_system.init();
    // execution_system.init();
}

void WorldSystem::restart() 
{
    std::cout << "Initializing World..." << std::endl;
    yingxuan_aim_particle_spawn_ms = 0.f;
    update_projectile_trail_particles(0.f);

    if (registry.renderRequests.has(game_over_ui)) {
        registry.remove_all_components_of(game_over_ui);
    }
    game_over = false;
    camera_initialized = false;
    death_fade_active = false;
    death_fade_timer_ms = 0.f;
    set_screen_darken(0.f);

    camera_pos = {0.f, 0.f};
    boss_intro_stage = BossIntroStage::Inactive;
    boss_intro_timer_ms = 0.f;
    boss_intro_pan_start = {0.f, 0.f};
    boss_ending_state = BossEndingState::Inactive;
    boss_finale_initialized = false;
    boss_ending_execute_branch = false;
    boss_ending_timer_ms = 0.f;
    boss_ending_camera_lock = {0.f, 0.f};
    boss_final_exit = Entity::invalid();
    clear_boss_ending_ui();
    screen_shake_timer_ms = 0.f;
    screen_shake_duration_ms = 0.f;
    screen_shake_amplitude = 0.f;
    screen_shake_current_offset = {0.f, 0.f};
    hit_flash_timer_ms = 0.f;
    last_player_hp = -1.f;
    pollution_system.reset();
    backpack_system.close();
    container_break_system.clear();
    intput_block_frame = 1;
    stage_elapsed_ms = 0.f;
    stage_kill_count = 0;

    clear_combat_input_latches();
    if (!registry.screenStates.entities.empty()) {
        Entity screen = registry.screenStates.entities[0];
        if (registry.screenStates.has(screen)) {
            registry.screenStates.get(screen).vignette_factor = 0.f;
            registry.screenStates.get(screen).darken_screen_factor = 0.f;
        }
    }

    // Clear existing entities
    while (registry.players.entities.size() > 0) {
        registry.remove_all_components_of(registry.players.entities.back());
    }
    while (registry.platforms.entities.size() > 0) {
        registry.remove_all_components_of(registry.platforms.entities.back());
    }
    while (registry.enemies.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemies.entities.back());
    }
    while (registry.enemy_spawners.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemy_spawners.entities.back());
    }
    while (registry.bossFathers.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossFathers.entities.back());
    }
    while (registry.bossChildCores.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossChildCores.entities.back());
    }
    while (registry.bossTurrets.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossTurrets.entities.back());
    }
    while (registry.bossFightStates.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossFightStates.entities.back());
    }
    while (registry.bossAnimationStates.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossAnimationStates.entities.back());
    }
    while (registry.bossHealthBars.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossHealthBars.entities.back());
    }
    while (registry.bossUIElements.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossUIElements.entities.back());
    }
    if (registry.pollutionStates.has(pollution_entity)) {
        registry.remove_all_components_of(pollution_entity);
    }
    while (registry.projectiles.entities.size() > 0) {
        registry.remove_all_components_of(registry.projectiles.entities.back());
    }
    while (registry.enemyBullets.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemyBullets.entities.back());
    }
    while (registry.itemComponents.entities.size() > 0) {
        registry.remove_all_components_of(registry.itemComponents.entities.back());
    }
    while (registry.destructibles.entities.size() > 0) {
        registry.remove_all_components_of(registry.destructibles.entities.back());
    }
    while (registry.tutorialTriggers.entities.size() > 0) {
        registry.remove_all_components_of(registry.tutorialTriggers.entities.back());
    }
    base_world_system.clear(*this);

    evacuation_system.clearAll();
    platform_entities.clear();
    while (registry.enemyPaths.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemyPaths.entities.back());
    }
    path_planning_system.clear_path_debug(enemy_path_debug_entities);
    path_planning_system.clear_vision_debug(enemy_vision_debug_entities);

    clearBackgrounds();

    // Create ground
    platform_entities.clear();
    if (tutorial_system.is_tutorial()) {
        load_level_from_file(tutorial_system.tutorial_map_path());
    } else {
        const std::string &level_path = next_level_path.empty()
                                            ? std::string("data/levels/level.txt")
                                            : next_level_path;
        load_level_from_file(level_path);
    }

    createBackgrounds();

    // reset platform scales
    for (Entity plat: registry.platforms.entities) {
        if (!registry.motions.has(plat)) continue;
        Motion &m = registry.motions.get(plat);
        m.scale = vec2(PLATFORM_TILE_SIZE, PLATFORM_TILE_SIZE);
    }

    if (registry.bossFightStates.entities.empty()) {
        destructible_spawn_system.spawn_random(8, tile_grid);
    }

    pollution_entity = Entity();
    PollutionState &pollution = registry.pollutionStates.emplace(pollution_entity);
    pollution.value = 0.f;
    pollution_system.init(pollution_entity);

    CharacterType ctype = CharacterType::Prototype;
    if (registry.characterIdentities.has(player_entity))
        ctype = registry.characterIdentities.get(player_entity).type;

    auto &anim = registry.spriteAnimations.emplace(player_entity);
    anim.frame_count = (ctype == CharacterType::Yingxuan) ? 2 : 7;
    anim.base_fps = 6.f;
    anim.max_fps = 14.f;
    anim.speed_for_max_fps = 200.f;
    anim.first_texture = get_character_texture(ctype, CharacterAnimState::Running, 0);

    registry.renderRequests.get(player_entity).used_texture = anim.first_texture;

    std::cout << "World initialized!" << std::endl;
}

void load_ammo_from_inventory(Entity player_entity) {
    if (!registry.players.has(player_entity)) {
        return;
    }
    Player &player = registry.players.get(player_entity);

    if (!registry.inventory.has(player_entity)) {
        player.current_magic = 0;
        return;
    }

    Inventory &inventory = registry.inventory.get(player_entity);
    int need = player.magic_capacity - player.current_magic;
    if (need <= 0) {
        return;
    }

    int loaded = consume_item(inventory, ItemId::Ammo, need);
    player.current_magic += loaded;

    if (loaded > 0) {
        std::cout << "Loaded " << loaded << ", ammo in bag " << count_item(inventory, ItemId::Ammo) << std::endl;
    }

}

static void ensure_item_quantity(Inventory &inventory, ItemId id, int quantity) {
    for (Item &item: inventory.items) {
        if (item.id == id) {
            item.quantity = std::max(item.quantity, quantity);
            return;
        }
    }
    inventory.items.push_back(Item{id, quantity});
}

bool WorldSystem::step(float elapsed_ms) {

    if (game_screen == GAME_SCREEN_ID::BASE_SCREEN) {
        return base_world_system.step(*this, elapsed_ms);
    }

    if (game_screen != GAME_SCREEN_ID::PLAYING_SCREEN) {
        return true;
    }

    // use for stage clear
    stage_elapsed_ms += elapsed_ms;

    for (Entity enemy_entity : registry.enemies.entities) 
    {
        Enemy& enemy = registry.enemies.get(enemy_entity);
        if (enemy.state == EnemyState::Dead && !enemy.count_death)
        {
            enemy.count_death = true;
            stage_kill_count++;
        }

    }

    if (stage_quit_confirm_visible) 
    {
        clear_combat_input_latches();
        return true;
    }

    if (renderer != nullptr && elapsed_ms > 0.f) {
        float instant_fps = 1000.f / elapsed_ms;

        if (smoothed_fps <= 0.f) {
            smoothed_fps = instant_fps;
        } else {
            smoothed_fps = smoothed_fps * 0.9f + instant_fps * 0.1f;
        }

        renderer->set_fps_value(smoothed_fps);
    }

    elapsed_ms = std::min(elapsed_ms, 60.f); // 30fps 上限
    execution_lock_ms = std::max(0.f, execution_lock_ms - elapsed_ms);
    float dt = elapsed_ms / 1000.f;

    if (intput_block_frame > 0) {
        --intput_block_frame;
        clear_combat_input_latches();
    }

    if (backpack_system.consume_return_to_base_request()) {
        return_to_base_after_run();
        return true;
    }

    if (backpack_system.is_open()) {
        backpack_system.step(elapsed_ms, player_entity);
        if (backpack_system.consume_return_to_base_request()) {
            return_to_base_after_run();
            return true;
        }
        return true;
    }

    if (!registry.players.has(player_entity)) return true;
    if (!registry.motions.has(player_entity)) return true;
    if (!registry.health.has(player_entity)) return true;
    if (!registry.inventory.has(player_entity)) return true;

    if (update_boss_intro(elapsed_ms)) {
        return true;
    }
    if (update_boss_ending(elapsed_ms)) {
        return true;
    }

    Player &player = registry.players.get(player_entity);
    Input &input = registry.inputs.get(player_entity);
    Motion &motion = registry.motions.get(player_entity);
    Physics &physics = registry.physics.get(player_entity);
    CombatStats &combat_stats = registry.combatStats.get(player_entity);

    bool player_executing = false;
    if (registry.playerExecutions.has(player_entity))
    {
        player_executing = registry.playerExecutions.get(player_entity).active;
    }
    Inventory& player_inventory = registry.inventory.get(player_entity);
    CharacterType current_character_type = CharacterType::Prototype;
    if (registry.characterIdentities.has(player_entity)) {
        current_character_type = registry.characterIdentities.get(player_entity).type;
    }

    pollution_system.step(dt, player_entity);


    if (last_player_hp < 0.f) {
        last_player_hp = registry.health.get(player_entity).hp;
    }

    if (registry.health.get(player_entity).hp < last_player_hp) {
        hit_flash_timer_ms = 1000.f;
    }
    last_player_hp = registry.health.get(player_entity).hp;

    if (hit_flash_timer_ms > 0.f) {
        hit_flash_timer_ms = std::max(0.f, hit_flash_timer_ms - elapsed_ms);
    }

    if (!registry.screenStates.entities.empty()) {
        Entity screen = registry.screenStates.entities[0];
        if (registry.screenStates.has(screen)) {
            float factor = hit_flash_timer_ms / 1000.f;
            registry.screenStates.get(screen).vignette_factor = std::clamp(factor, 0.f, 1.f);
        }
    }

    if (game_over) {

        if (death_fade_active) 
        {
            death_fade_timer_ms = std::max(0.f, death_fade_timer_ms - elapsed_ms);
            const float t = 1.f - death_fade_timer_ms / DEATH_FADE_TOTAL_MS;
            set_screen_darken(std::clamp(t, 0.f, 1.f));

            if (death_fade_timer_ms <= 0.f) 
            {
                death_fade_active = false;
            }
        } 
        else 
        {
            set_screen_darken(1.f);
        }

        if (input.key_R_pressed) 
        {
            input.key_R_pressed = false;
            if (tutorial_system.is_tutorial()) 
            {
                restart();
                tutorial_system.apply_player_boost(player_entity);
            } 
            else 
            {
                if (registry.inventory.has(player_entity)) 
                {
                    registry.inventory.get(player_entity).items.clear();
                }
                base_system.return_from_playing(player_entity);
                enter_base_screen();
            }
        }
        return true;
    }

    if (input.key_1_pressed) {
        input.key_1_pressed = false;

        ItemUseResult result = try_use_item(player_entity, ItemId::Pill);
        if (result == ItemUseResult::Success) {
            if (audio_system) {
                audio_system->play_sound("healing");
            }
        }
    }

    if (current_character_type == CharacterType::Yingxuan &&
        registry.yingxuanShields.has(player_entity)) {
        YingxuanShield& shield = registry.yingxuanShields.get(player_entity);

        if (shield.active) {
            if ((unsigned int) shield.visual_entity == 0 ||
                !registry.motions.has(shield.visual_entity) ||
                !registry.renderRequests.has(shield.visual_entity)) {
                shield.visual_entity = create_yingxuan_shield_fx();
            }

            if (registry.motions.has(shield.visual_entity)) {
                Motion& shield_motion = registry.motions.get(shield.visual_entity);
                shield_motion.position = motion.position;

                const float player_width = std::abs(motion.scale.x);
                const float player_height = std::abs(motion.scale.y);
                const float shield_size = std::max(player_width, player_height) * 1.5f;
                shield_motion.scale = {shield_size, shield_size};
            }
        } else if ((unsigned int) shield.visual_entity != 0) {
            if (registry.motions.has(shield.visual_entity) ||
                registry.renderRequests.has(shield.visual_entity)) {
                registry.remove_all_components_of(shield.visual_entity);
            }
            shield.visual_entity = Entity{};
        }
    }

    talisman_sys.step(elapsed_ms);

    {
        std::vector<Entity> expired_marks;
        for (Entity enemy : registry.yingxuanMarkedTargets.entities) {
            if (!registry.yingxuanMarkedTargets.has(enemy)) continue;

            YingxuanMarkedTarget& mark = registry.yingxuanMarkedTargets.get(enemy);
            mark.timer_ms = std::max(0.f, mark.timer_ms - elapsed_ms);
            if (mark.timer_ms <= 0.f) {
                expired_marks.push_back(enemy);
            }
        }

        for (Entity enemy : expired_marks) {
            if (registry.yingxuanMarkedTargets.has(enemy)) {
                registry.yingxuanMarkedTargets.remove(enemy);
            }
        }
    }

    {
        std::vector<Entity> expired_stuns;
        for (Entity enemy : registry.yingxuanStuns.entities) {
            if (!registry.yingxuanStuns.has(enemy)) continue;

            YingxuanStun& stun = registry.yingxuanStuns.get(enemy);
            stun.timer_ms = std::max(0.f, stun.timer_ms - elapsed_ms);

            if (registry.motions.has(enemy)) {
                registry.motions.get(enemy).velocity.x = 0.f;
            }

            if (registry.enemies.has(enemy)) {
                Enemy& enemy_comp = registry.enemies.get(enemy);
                if (enemy_comp.state != EnemyState::Dead) {
                    enemy_comp.state = EnemyState::Stunned;
                }
            }

            if (stun.timer_ms <= 0.f) {
                expired_stuns.push_back(enemy);
            }
        }

        for (Entity enemy : expired_stuns) {
            if (registry.yingxuanStuns.has(enemy)) {
                registry.yingxuanStuns.remove(enemy);
            }

            if (!registry.enemies.has(enemy)) continue;

            Enemy& enemy_comp = registry.enemies.get(enemy);
            if (enemy_comp.state == EnemyState::Dead) continue;

            bool keep_existing_stun = false;
            if (registry.staggers.has(enemy)) {
                const Stagger& st = registry.staggers.get(enemy);
                keep_existing_stun = st.stunned_time > 0.f;
            }

            if (!keep_existing_stun) {
                enemy_comp.state = EnemyState::Idle;
            }
        }
    }

    ////////// PLAYER STUNED ///////////
    bool player_in_hitstun = false;

    if (registry.hitstuns.has(player_entity)) {
        Hitstun &hs = registry.hitstuns.get(player_entity);
        hs.timer_ms -= elapsed_ms;

        player_in_hitstun = (hs.timer_ms > 0.f);

        if (!player_in_hitstun) {
            registry.hitstuns.remove(player_entity);
        } else {
            if (registry.renderRequests.has(player_entity)) {

                CharacterType ctype = registry.characterIdentities.get(player_entity).type;
                registry.renderRequests.get(player_entity).used_texture =
                        get_character_texture(ctype, CharacterAnimState::Attacked, 0);
            }

            motion.velocity.x = 0.f;
        }
    }
    ////////// PLAYER STUNED ///////////

    /////////// DODGE ////////////
    Dodge &dodge = registry.dodges.get(player_entity);
    dodge.cooldown_ms = std::max(0.f, dodge.cooldown_ms - elapsed_ms);

    if (dodge.active) {
        dodge.timer_ms -= elapsed_ms;

        motion.velocity.x = dodge.direction * dodge.speed;

        if (dodge.timer_ms <= 0.f) {
            dodge.active = false;
            motion.velocity.x = 0.f;
        }
    }

    bool player_q_casting = false;
    if (registry.playerQSkillCasts.has(player_entity)) {
        player_q_casting = registry.playerQSkillCasts.get(player_entity).active;
    }

    if (input.key_shift_pressed) {
        input.key_shift_pressed = false;

        if (!dodge.active && !player_in_hitstun && !player_executing &&
            dodge.cooldown_ms <= 0.f && execution_lock_ms <= 0.f && !player_q_casting) {
            float dodge_dir = 0.f;

            if (input.left_pressed) dodge_dir = -1.f;
            if (input.right_pressed) dodge_dir = 1.f;

            if (dodge_dir == 0.f) {
                dodge_dir = (motion.scale.x >= 0.f) ? 1.f : -1.f;
            }

            dodge.active = true;
            dodge.timer_ms = dodge.duration_ms;
            dodge.cooldown_ms = dodge.cooldown_max_ms;
            dodge.direction = dodge_dir;

            motion.velocity.x = dodge.direction * dodge.speed;

            player.shoot_cd = std::max(player.shoot_cd, 100.f);
        }
    }

    bool player_e_casting = false;
    if (current_character_type != CharacterType::Yingxuan &&
        registry.playerESkillCasts.has(player_entity)) {
        player_e_casting = registry.playerESkillCasts.get(player_entity).active;
    }

    const bool emit_yingxuan_aim_particles =
        current_character_type == CharacterType::Yingxuan &&
        input.right_down &&
        !player_in_hitstun &&
        !player_executing &&
        !player_e_casting &&
        !player_q_casting &&
        !dodge.active &&
        player.reload_cd <= 0.f;

    if (emit_yingxuan_aim_particles) {
        const float foot_y = motion.position.y + std::abs(motion.scale.y) * 0.42f;
        const vec2 spawn_origin = vec2(motion.position.x, foot_y);

        yingxuan_aim_particle_spawn_ms -= elapsed_ms;
        while (yingxuan_aim_particle_spawn_ms <= 0.f) {
            spawn_yingxuan_aim_particle(spawn_origin);
            yingxuan_aim_particle_spawn_ms += kYingxuanAimParticleSpawnIntervalMs;
        }
    } else {
        yingxuan_aim_particle_spawn_ms = 0.f;
    }

    update_yingxuan_aim_particles(elapsed_ms);
    update_projectile_trail_emitters(elapsed_ms);
    update_projectile_trail_particles(elapsed_ms);

    float target_direction = 0.f;
    bool is_reloading = player.reload_cd > 0.f;

    if (!player_in_hitstun && !dodge.active && !player_executing && !player_e_casting && !player_q_casting) {
        if (input.left_pressed)
            target_direction -= 1.f;
        if (input.right_pressed)
            target_direction += 1.f;
    }
    /////////// DODGE ////////////

    float run_facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
    if (target_direction > 0.f) {
        run_facing = 1.f;
    } else if (target_direction < 0.f) {
        run_facing = -1.f;
    }

    if (!dodge.active) {
        if (target_direction != 0.f) {
            float target_velocity = target_direction * motion.move_speed * aim_system.speed_multiplier();
            float acceleration_step = motion.acceleration * dt;

            if (motion.velocity.x < target_velocity) {
                motion.velocity.x = std::min(motion.velocity.x + acceleration_step, target_velocity);
            } else if (motion.velocity.x > target_velocity) {
                motion.velocity.x = std::max(motion.velocity.x - acceleration_step, target_velocity);
            }
        } else {
            float deceleration_step = motion.deceleration * dt;

            if (motion.velocity.x > 0.f) {
                motion.velocity.x = std::max(motion.velocity.x - deceleration_step, 0.f);
            } else if (motion.velocity.x < 0.f) {
                motion.velocity.x = std::min(motion.velocity.x + deceleration_step, 0.f);
            }
        }
    }

    auto perf_frame_begin = std::chrono::high_resolution_clock::now();

    auto perf_enemy_begin = std::chrono::high_resolution_clock::now();
    update_enemy_spawners(dt);
    enemy_ai_system.step(elapsed_ms, player_entity);
    auto perf_enemy_end = std::chrono::high_resolution_clock::now();

    auto perf_path_begin = std::chrono::high_resolution_clock::now();
    path_planning_system.update_paths(dt, player_entity, tile_grid, debug_show_enemy_paths);
    if (debug_show_enemy_paths) {
        path_planning_system.rebuild_path_debug(tile_grid, enemy_path_debug_entities);
    } else {
        path_planning_system.clear_path_debug(enemy_path_debug_entities);
    }
    if (debug_show_enemy_vision) {
        path_planning_system.rebuild_vision_debug(tile_grid, enemy_vision_debug_entities);
    } else {
        path_planning_system.clear_vision_debug(enemy_vision_debug_entities);
    }
    auto perf_path_end = std::chrono::high_resolution_clock::now();

    auto perf_boss_begin = std::chrono::high_resolution_clock::now();
    boss_animation_system.step(elapsed_ms);
    boss_system.step(elapsed_ms, player_entity);

    if (game_screen == GAME_SCREEN_ID::PLAYING_SCREEN && next_level_path == "data/levels/boss.txt" && boss_system.has_active_fight()) 
    {
        const BossPhase phase = boss_system.get_current_phase();
        bgm_system.sync_for_screen(game_screen, tutorial_system.is_tutorial(), next_level_path, &phase);
    }

    auto perf_boss_end = std::chrono::high_resolution_clock::now();

    {
        float shake_duration_ms = 0.f;
        float shake_amplitude = 0.f;
        if (boss_system.consume_screen_shake_request(shake_duration_ms, shake_amplitude)) {
            trigger_screen_shake(shake_duration_ms, shake_amplitude);
        }
    }

    auto perf_physics_begin = std::chrono::high_resolution_clock::now();
    physics_system.step(elapsed_ms);
    enemy_bullet_system.step(elapsed_ms, player_entity);
    // bullet_hit_system.step(elapsed_ms);
    enemy_animation_system.step(elapsed_ms);
    item_pickup_system.step(elapsed_ms, player_entity);
    clamp_to_screen();
    update_interactions(dt);
    if (boss_ending_state != BossEndingState::Inactive && boss_ending_state != BossEndingState::AwaitingChoice) {
        return update_boss_ending(0.f);
    }
    auto perf_physics_end = std::chrono::high_resolution_clock::now();

    auto perf_frame_end = std::chrono::high_resolution_clock::now();

    float enemy_ms = std::chrono::duration<float, std::milli>(perf_enemy_end - perf_enemy_begin).count();
    float path_ms = std::chrono::duration<float, std::milli>(perf_path_end - perf_path_begin).count();
    float boss_ms = std::chrono::duration<float, std::milli>(perf_boss_end - perf_boss_begin).count();
    float physics_ms = std::chrono::duration<float, std::milli>(perf_physics_end - perf_physics_begin).count();
    float frame_ms = std::chrono::duration<float, std::milli>(perf_frame_end - perf_frame_begin).count();

    if (performance_debug_enabled) 
    {
        perf_accumulated_frames++;
        perf_enemy_ms_total += enemy_ms;
        perf_path_ms_total += path_ms;
        perf_boss_ms_total += boss_ms;
        perf_physics_ms_total += physics_ms;
        perf_world_ms_total += frame_ms;

        if (perf_accumulated_frames % 120 == 0) 
        {
            debug_print_performance_snapshot();
        }
    }

    if (input.key_E_pressed && current_character_type == CharacterType::Yingxuan) {
        yingxuan_skill_e_system.try_activate(player_entity);
        input.key_E_pressed = false;
    }

    if (current_character_type == CharacterType::Yingxuan) {
        yingxuan_skill_e_system.step(elapsed_ms);
        yingxuan_q_system.step(elapsed_ms, player_entity);
    } else {
        skill_e_system.step(elapsed_ms, player_entity);
        skill_q_system.step(elapsed_ms, player_entity);
    }

    if (registry.health.get(player_entity).hp <= 0.f) 
    {
        if (!game_over) 
        {
            game_over = true;
            death_fade_active = true;
            death_fade_timer_ms = DEATH_FADE_TOTAL_MS;
            game_over_ui = create_game_over_ui();
        }
        return true;
    }

    if (!player_executing && input.space_pressed && !input.right_down && !player_e_casting && !player_q_casting) {
        bool falling_or_still = (motion.velocity.y >= -10.f);
        if (player.is_grounded && falling_or_still) {
            motion.velocity.y = -motion.jump_force;
            player.is_grounded = false;
        }
        input.space_pressed = false;
    }

    float cam_x = motion.position.x - WINDOW_WIDTH_PX * 0.5f;
    float cam_y = motion.position.y - WINDOW_HEIGHT_PX * 0.5f;
    cam_x = std::clamp(cam_x, 0.f, std::max(0.f, LEVEL_WIDTH_PX - (float) WINDOW_WIDTH_PX));
    cam_y = std::clamp(cam_y, 0.f, std::max(0.f, LEVEL_HEIGHT_PX - (float) WINDOW_HEIGHT_PX));
    vec2 cam_target = {cam_x, cam_y};
    if (!camera_initialized) {
        camera_pos = cam_target;
        camera_initialized = true;
    } else {
        float alpha = std::clamp(dt * 5.f, 0.f, 1.f);
        camera_pos = camera_pos + (cam_target - camera_pos) * alpha;
    }
    renderer->set_camera(camera_pos + get_screen_shake_offset(elapsed_ms));
    updateBackgrounds();
    update_boss_ending_ui();
    bool click_on_exec = execution_system.is_click_on_marker(player_entity, camera_pos.x, camera_pos.y);
    bool execution = execution_system.step(elapsed_ms, player_entity, camera_pos.x, camera_pos.y);
    bool click_on_container = container_break_system.is_click_on_marker(player_entity, camera_pos.x, camera_pos.y);
    bool broke_container = container_break_system.step(elapsed_ms, player_entity, camera_pos.x, camera_pos.y);
    if (execution) {
        execution_lock_ms = std::max(execution_lock_ms, 350.f);
    }

    player.shoot_cd = std::max(0.f, player.shoot_cd - elapsed_ms);
    player.precision_shoot_cd = std::max(0.f, player.precision_shoot_cd - elapsed_ms);
    player.hip_fire_anim_ms = std::max(0.f, player.hip_fire_anim_ms - elapsed_ms);
    player.hip_fire_run_frame_ms = std::max(0.f, player.hip_fire_run_frame_ms - elapsed_ms);
    player.reload_cd = std::max(0.f, player.reload_cd - elapsed_ms);

    // check that the current character is fence or not

    if (registry.characterIdentities.has(player_entity))
    {
        current_character_type = registry.characterIdentities.get(player_entity).type;
    }
    bool is_fence_player = (current_character_type == CharacterType::Fence);
    const float reload_duration_ms =
        (current_character_type == CharacterType::Yingxuan)
            ? combat_stats.final_reload_time_ms * RELOAD_CD_YINGXUAN_MULTIPLIER
            : combat_stats.final_reload_time_ms;

    // Start: Hipshot
    if (!player.disable_auto_reload && !player.reload_pending && player.reload_cd <= 0.f && player.current_magic <= 0) {
        if (count_item(player_inventory, ItemId::Ammo) > 0) {
            load_ammo_from_inventory(player_entity);
        }
        player.reload_pending = false;
    }


    if (player.reload_pending && player.reload_cd <= 0.f) {
        if (count_item(player_inventory, ItemId::Ammo) > 0) {
            load_ammo_from_inventory(player_entity);
        }
        player.reload_pending = false;
    }

    PrecisionWeaponType current_precision_weapon = PrecisionWeaponType::Pistol;
    int precision_ammo_cost = 1;
    float precision_cd_ms = PRECISION_SHOT_CD_PROTOTYPE;

    if (registry.weaponStates.has(player_entity)) {
        const WeaponState &ws = registry.weaponStates.get(player_entity);
        current_precision_weapon = ws.current;

        switch (ws.current) {
            case PrecisionWeaponType::Pistol:
                precision_ammo_cost = 1;
                precision_cd_ms = 500.f;
                break;
            case PrecisionWeaponType::Shotgun:
                precision_ammo_cost = ws.shotgun_ammo_cost;
                precision_cd_ms = 650.f;
                break;
            case PrecisionWeaponType::Magnum:
                precision_ammo_cost = ws.magnum_ammo_cost;
                precision_cd_ms = 800.f;
                break;
        }
    }

    CharacterType hipshot_character_type = CharacterType::Prototype;
    if (registry.characterIdentities.has(player_entity)) {
        hipshot_character_type = registry.characterIdentities.get(player_entity).type;
    }

    int hipshot_ammo_cost = 1;
    float hipshot_cd_ms = SHOT_CD_PROTOTYPE;
    if (hipshot_character_type == CharacterType::Yingxuan) {
        hipshot_ammo_cost = 5;
        hipshot_cd_ms = 300.f;
    }

    bool precision_hipshot_ammo_check = player.current_magic >= 1;
    bool precision_ammo_check = player.current_magic >= precision_ammo_cost;
    bool hipshot_ammo_check = player.current_magic >= hipshot_ammo_cost;

    bool cd_check = player.shoot_cd <= 0.f;
    bool precision_cd_check = player.precision_shoot_cd <= 0.f;

    if (hipshot_character_type == CharacterType::Yingxuan &&
        input.left_down && !input.right_down &&
        !is_reloading &&
        !player.reload_pending &&
        !player.disable_auto_reload &&
        player.current_magic > 0 &&
        player.current_magic < hipshot_ammo_cost) {
        if (count_item(player_inventory, ItemId::Ammo) > 0) {
            player.reload_pending = true;
            player.reload_cd = reload_duration_ms;
            if (audio_system) {
                audio_system->play_sound("reloading");
            }
        }
    }

    if (input.key_R_pressed && !player_e_casting) {
        input.key_R_pressed = false;

        if (!is_reloading && player.current_magic < player.magic_capacity) {
            int ammo_in_bag = count_item(player_inventory, ItemId::Ammo);

            if (ammo_in_bag > 0) {
                player.disable_auto_reload = false;
                player.reload_pending = true;
                // player.current_magic = 0;
                player.reload_cd = reload_duration_ms;
                std::cout << "Key R pressed, reloading..." << std::endl;
                if (audio_system) {
                    audio_system->play_sound("reloading");
                }
            } else {
                std::cout << "No ammo in inventory" << std::endl;
            }


        }
    }

    if (is_fence_player && input.left_clicked && !player.disable_auto_reload)
    {
        bool can_try_click_reload =
            !is_reloading &&
            !player_executing &&
            !player_e_casting &&
            !player_q_casting &&
            !click_on_container &&
            !broke_container;

        if (can_try_click_reload)
        {
            int ammo_in_bag = count_item(player_inventory, ItemId::Ammo);

            bool trying_precision = input.right_down;
            bool trying_hipshot = !input.right_down;

            bool lacks_ammo_for_this_shot =
                (trying_precision && player.current_magic < precision_ammo_cost) ||
                (trying_hipshot && player.current_magic < 1);

            if (lacks_ammo_for_this_shot && ammo_in_bag > 0)
            {
                player.reload_pending = true;
                player.reload_cd = reload_duration_ms;

                if (audio_system)
                {
                    audio_system->play_sound("reloading");
                }

                input.left_clicked = false;
            }
        }
    }

    bool can_fire_precision = (input.right_down && input.left_clicked)
            && precision_cd_check 
            && !is_reloading 
            && precision_ammo_check
            && player.is_grounded
            && !click_on_container
            && !broke_container
            && !player_executing
            && !player_e_casting 
            && !player_q_casting;

    precision_shot_system.step(elapsed_ms, player_entity, aim_system.is_aiming(), camera_pos.x, camera_pos.y,
                               can_fire_precision);

    

    if (can_fire_precision) {
        player.current_magic -= precision_ammo_cost;
        player.precision_shoot_cd = precision_cd_ms;

        std::cout << "Current magic: " << player.current_magic << std::endl;

        if (!is_fence_player && player.current_magic <= 0 && (!player.disable_auto_reload)) {
            if (count_item(player_inventory, ItemId::Ammo) > 0) {
                std::cout << "Automatic reloading" << std::endl;
                player.reload_cd = reload_duration_ms;
                player.reload_pending = true;
                if (audio_system) {
                    audio_system->play_sound("reloading");
                }
            }
        }

        if (audio_system) {
            switch (current_precision_weapon) {
                case PrecisionWeaponType::Pistol:
                    audio_system->play_sound("shooting_pistol");
                    break;
                case PrecisionWeaponType::Shotgun:
                    audio_system->play_sound("shooting_shotgun");
                    break;
                case PrecisionWeaponType::Magnum:
                    audio_system->play_sound("shooting_magnum");
                    break;
            }
        }

    }

    bool can_fire_hipshot = (input.left_down && !input.right_down) 
        && cd_check 
        && !is_reloading 
        && hipshot_ammo_check
        && execution_lock_ms <= 0.f 
        && !click_on_exec 
        && !click_on_container
        && !broke_container
        && !player_executing
        && !player_e_casting 
        && !player_q_casting;

    if (player_executing || player_q_casting)
    {
        motion.velocity.x = 0.f;
    }

    if (can_fire_hipshot) {
        hipshot_system.set_camera(camera_pos);
        hipshot_system.set_player(motion.position);
        hipshot_system.shoot();
        if (audio_system) {
            audio_system->play_sound("shooting_hipshot", 0, 1);
        }

        player.current_magic -= hipshot_ammo_cost;
        std::cout << "Current magic: " << player.current_magic << std::endl; // for test
        player.shoot_cd = hipshot_cd_ms;

        if (current_character_type == CharacterType::Yingxuan && registry.skill_q.has(player_entity)) {
            Skill_Q& skill_q = registry.skill_q.get(player_entity);
            skill_q.current_charge = std::min(skill_q.current_charge + 2.f, skill_q.max_charge);
        }

        player.hip_fire_anim_ms = 140.f;
        player.hip_fire_run_frame_ms = 0.f;

        if (!is_fence_player && player.current_magic <= 0 && (!player.disable_auto_reload)) {
            if (count_item(player_inventory, ItemId::Ammo) > 0) {
                std::cout << "Automatic reloading" << std::endl;
                player.reload_cd = reload_duration_ms;
                player.reload_pending = true;
                if (audio_system) {
                    audio_system->play_sound("reloading");
                }
            }
        }
    }

    if (!registry.projectiles.entities.empty()) {
        float dt = elapsed_ms / 1000.f;

        for (Entity bullet: registry.projectiles.entities) {
            if (!registry.motions.has(bullet)) {
                continue;
            }
            auto &motion = registry.motions.get(bullet);
            motion.position += motion.velocity * dt;
        }
    }

    for (uint i = 0; i < registry.deathTimer.size();) {
        Entity entity = registry.deathTimer.entities[i];
        auto &death_timer = registry.deathTimer.get(entity);
        death_timer.timer -= elapsed_ms;

        if (death_timer.timer <= 0.f) {
            registry.remove_all_components_of(entity);
        } else {
            ++i;
        }
    }
    // End: Hipshot

    float idle_facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
    {
        // mouse screen -> world
        vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;

        // dead zone to avoid jitter when mouse is near the player
        const float dead_zone_px = 4.f;

        float dx = mouse_world.x - motion.position.x;
        if (dx > dead_zone_px) {
            idle_facing = 1.f;
        } else if (dx < -dead_zone_px) {
            idle_facing = -1.f;
        }
    }

    CharacterType ctype = CharacterType::Prototype;
    if (registry.characterIdentities.has(player_entity))
        ctype = registry.characterIdentities.get(player_entity).type;

    if (registry.spriteAnimations.has(player_entity)) {
        SpriteAnimation &anim = registry.spriteAnimations.get(player_entity);
        RenderRequest &rr = registry.renderRequests.get(player_entity);

        if (player_in_hitstun) {
            anim.playing = false;
            anim.frame = 0;
            anim.timer_ms = 0.f;

            rr.used_texture = get_character_texture(ctype, CharacterAnimState::Attacked, 0);

            float facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
            motion.scale = get_player_scale_from_texture(get_character_texture(ctype, CharacterAnimState::Attacked, 0));
            motion.scale.x = std::abs(motion.scale.x) * facing;
        } else if (player_executing) {
            anim.playing = false;
            anim.frame = 0;
            anim.timer_ms = 0.f;

            CharacterAnimState exec_state = CharacterAnimState::Execution;
            float facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
            int exec_frame = 0;

            if (registry.playerExecutions.has(player_entity)) {
                const PlayerExecution& pe = registry.playerExecutions.get(player_entity);
                facing = pe.facing;

                if (pe.kind == PlayerExecutionKind::ContainerBreak && ctype == CharacterType::Fence)
                    exec_state = CharacterAnimState::ContainerBreak;
                else {
                    exec_state = CharacterAnimState::Execution;
                    if (ctype == CharacterType::Yingxuan && pe.duration_ms > 0.f) {
                        const float elapsed_ratio = 1.f - std::clamp(pe.timer_ms / pe.duration_ms, 0.f, 1.f);
                        exec_frame = std::clamp((int) (elapsed_ratio * 5.f), 0, 4);
                    }
                }
            }

            rr.used_texture = get_character_texture(ctype, exec_state, exec_frame);

            motion.scale =
                    get_player_scale_from_texture(get_character_texture(ctype, exec_state, exec_frame));
            motion.scale.x = std::abs(motion.scale.x) * facing;
        } else if (player_e_casting && current_character_type != CharacterType::Yingxuan) {
            anim.playing = false;
            anim.timer_ms = 0.f;

            const PlayerESkillCast &cast = registry.playerESkillCasts.get(player_entity);

            TEXTURE_ASSET_ID tex = get_character_texture(ctype, CharacterAnimState::ESkill, 0);
            int current_frame = cast.frame;

            if (current_frame == 0) {
                tex = get_character_texture(ctype, CharacterAnimState::ESkill, 0);
            } else if (current_frame == 1) {
                tex = get_character_texture(ctype, CharacterAnimState::ESkill, 1);
            } else if (current_frame == 2) {
                tex = get_character_texture(ctype, CharacterAnimState::ESkill, 2);
            } else if (current_frame == 3) {
                tex = get_character_texture(ctype, CharacterAnimState::ESkill, 3);
            }

            rr.used_texture = tex;

            vec2 skill_scale = get_player_scale_from_texture(tex);
            motion.scale = skill_scale;
            motion.scale.x = std::abs(skill_scale.x) * cast.facing;
        } else if (player_q_casting) {
            anim.playing = false;
            anim.timer_ms = 0.f;

            const PlayerQSkillCast &cast = registry.playerQSkillCasts.get(player_entity);

            TEXTURE_ASSET_ID tex = get_character_texture(ctype, CharacterAnimState::QSkill, 0);;
            int current_frame = cast.frame;

            if (current_frame == 0) {
                tex = get_character_texture(ctype, CharacterAnimState::QSkill, 0);
            } else if (current_frame == 1) {
                tex = get_character_texture(ctype, CharacterAnimState::QSkill, 1);
            } else if (current_frame == 2) {
                tex = get_character_texture(ctype, CharacterAnimState::QSkill, 2);
            }

            rr.used_texture = tex;

            vec2 skill_scale = get_player_scale_from_texture(tex);
            motion.scale = skill_scale;
            motion.scale.x = std::abs(skill_scale.x) * cast.facing;
        } else {
            float speed = std::abs(motion.velocity.x);
            const float stop_threshold = 5.f;
            const bool aiming = input.right_down;
            const bool moving = speed >= stop_threshold;
            const bool falling = (!player.is_grounded && motion.velocity.y > 0.f);
            const bool in_air = !player.is_grounded;
            const bool dodging = dodge.active;
            const bool hip_firing = (player.hip_fire_anim_ms > 0.f) && !aiming;
            const bool reloading = player.reload_cd > 0.f;

            const vec2 PLAYER_SCALE = get_character_base_scale(ctype, CharacterAnimState::Standing);
            const vec2 RUN_SCALE = get_character_base_scale(ctype, CharacterAnimState::Running, 0);
            
            const vec2 AIM_SCALE =
            (ctype == CharacterType::Fence)
                ? get_character_base_scale(ctype, CharacterAnimState::Aiming, current_precision_weapon, 0)
                : get_character_base_scale(ctype, CharacterAnimState::Aiming);

            const vec2 JUMP_SCALE = get_character_base_scale(ctype, CharacterAnimState::Jump);
            const vec2 DODGE_SCALE = get_character_base_scale(ctype, CharacterAnimState::Dodge);
            const bool is_yingxuan = (ctype == CharacterType::Yingxuan);
            constexpr float yingxuan_run_transition_ms = 90.f;
            constexpr float yingxuan_run_loop_slowdown = 2.5f;

            auto clear_running_transition = [&]() {
                anim.running_last_frame = false;
                anim.running_transition_exit = false;
                anim.running_transition_ms = 0.f;
            };

            auto reset_anim_if_changed = [&](TEXTURE_ASSET_ID first_tex, int frame_count) {
                if (anim.first_texture != first_tex || anim.frame_count != frame_count) {
                    anim.first_texture = first_tex;
                    anim.frame_count = frame_count;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;
                }
            };

            if (dodging) {
                clear_running_transition();
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;

                int dodge_frame = 0;
                if (ctype == CharacterType::Yingxuan) {
                    const float elapsed_in_dodge = dodge.duration_ms - std::max(0.f, dodge.timer_ms);
                    const float dodge_progress = (dodge.duration_ms > 0.f)
                        ? std::clamp(elapsed_in_dodge / dodge.duration_ms, 0.f, 1.f)
                        : 1.f;

                    if (dodge_progress < 0.25f) {
                        dodge_frame = 0;
                    } else if (dodge_progress < 0.75f) {
                        dodge_frame = 1;
                    } else if (dodge_progress < 0.875f) {
                        dodge_frame = 2;
                    } else {
                        dodge_frame = 3;
                    }
                }

                rr.used_texture = get_character_texture(ctype, CharacterAnimState::Dodge, dodge_frame);

                float facing = (dodge.direction >= 0.f) ? 1.f : -1.f;
                motion.scale = DODGE_SCALE;
                motion.scale.x = std::abs(motion.scale.x) * facing;
            } else if (reloading) {
                clear_running_transition();
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;

                float facing = moving ? run_facing : idle_facing;

                const float reload_total = std::max(1.f, reload_duration_ms);
                float t = 1.f - std::clamp(player.reload_cd / reload_total, 0.f, 1.f);

                int reload_frame = 0;
                if (ctype == CharacterType::Yingxuan) {
                    if (t < 0.25f) {
                        reload_frame = 0;
                    } else if (t < 0.5f) {
                        reload_frame = 1;
                    } else if (t < 0.75f) {
                        reload_frame = 2;
                    } else {
                        reload_frame = 3;
                    }
                } else {
                    if (t < 1.f / 3.f) {
                        reload_frame = 0;
                    } else if (t < 2.f / 3.f) {
                        reload_frame = 1;
                    } else {
                        reload_frame = 2;
                    }
                }

                rr.used_texture = get_character_texture(ctype, CharacterAnimState::Reloading, reload_frame);

                motion.scale = get_character_base_scale(ctype, CharacterAnimState::Reloading, reload_frame);
                motion.scale.x = std::abs(motion.scale.x) * facing;
            } else if (in_air) {
                clear_running_transition();
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
                rr.used_texture = get_character_texture(ctype, CharacterAnimState::Jump, 0);

                float facing = moving ? run_facing : idle_facing;
                motion.scale = JUMP_SCALE;
                motion.scale.x = std::abs(motion.scale.x) * facing;
            } else if (aiming && !falling) {
                clear_running_transition();
                float facing = idle_facing;
                if (moving) {
                    facing = run_facing;
                }

                motion.scale = AIM_SCALE;
                motion.scale.x = std::abs(motion.scale.x) * facing;

                if (ctype == CharacterType::Yingxuan) {
                    anim.playing = false;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;
                    rr.used_texture = get_character_texture(ctype, CharacterAnimState::Aiming, 0);
                } else if (!moving) {
                    anim.playing = false;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;
                    rr.used_texture =
                    (ctype == CharacterType::Fence)
                        ? get_character_texture(ctype, CharacterAnimState::Aiming, current_precision_weapon, 0)
                        : get_character_texture(ctype, CharacterAnimState::Aiming, 0);


                } else {
                    const int aiming_walk_frames =
                        (ctype == CharacterType::Fence || ctype == CharacterType::Yingxuan) ? 4 : 3;

                    reset_anim_if_changed(
                        (ctype == CharacterType::Fence)
                            ? get_character_texture(ctype, CharacterAnimState::WalkingAiming, current_precision_weapon, 0)
                            : get_character_texture(ctype, CharacterAnimState::WalkingAiming, 0),
                        aiming_walk_frames);
                    
                    anim.playing = true;

                    float t = speed / anim.speed_for_max_fps;
                    t = std::clamp(t, 0.f, 1.f);

                    float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
                    float frame_ms = 1000.f / fps;

                    anim.timer_ms += elapsed_ms;
                    while (anim.timer_ms >= frame_ms) {
                        anim.timer_ms -= frame_ms;
                        anim.frame = (anim.frame + 1) % anim.frame_count;
                    }

                    rr.used_texture = (TEXTURE_ASSET_ID) ((int) anim.first_texture + anim.frame);
                }
            } else if (hip_firing) {
                clear_running_transition();
                const bool backpedal_shot = moving && (idle_facing != run_facing);
                float facing = backpedal_shot ? idle_facing : (moving ? run_facing : idle_facing);

                if (!moving) {
                    anim.playing = false;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;

                    rr.used_texture = get_character_texture(ctype, CharacterAnimState::Shooting, 0);

                    motion.scale = get_character_base_scale(ctype, CharacterAnimState::Shooting, 0);
                    motion.scale.x = std::abs(motion.scale.x) * facing;
                } else {
                    if (ctype != CharacterType::Prototype) {
                        if (player.hip_fire_run_frame_ms <= 0.f) {
                            player.hip_fire_run_frame = (player.hip_fire_run_frame + 1) % 6;
                            player.hip_fire_run_frame_ms = 75.f;
                        }

                        const int anim_frame = backpedal_shot
                                                   ? (5 - player.hip_fire_run_frame)
                                                   : player.hip_fire_run_frame;

                        rr.used_texture = get_character_texture(
                            ctype,
                            CharacterAnimState::ShootingRunning,
                            anim_frame
                        );

                        motion.scale = get_character_base_scale(
                            ctype,
                            CharacterAnimState::ShootingRunning,
                            anim_frame
                        );
                        motion.scale.x = std::abs(motion.scale.x) * facing;

                        anim.playing = false;
                        anim.frame = 0;
                        anim.timer_ms = 0.f;
                    } else {
                        rr.used_texture = get_character_texture(ctype, CharacterAnimState::Shooting, 0);
                        motion.scale = get_character_base_scale(ctype, CharacterAnimState::Shooting, 0);
                        motion.scale.x = std::abs(motion.scale.x) * facing;

                        anim.playing = false;
                        anim.frame = 0;
                        anim.timer_ms = 0.f;
                    }
                }
            } else {
                if (!moving) {
                    if (is_yingxuan && anim.running_last_frame) {
                        anim.running_last_frame = false;
                        anim.running_transition_exit = true;
                        anim.running_transition_ms = yingxuan_run_transition_ms;
                        anim.frame = 0;
                        anim.timer_ms = 0.f;
                    }

                    if (is_yingxuan && anim.running_transition_exit && anim.running_transition_ms > 0.f) {
                        anim.playing = false;
                        anim.running_transition_ms = std::max(0.f, anim.running_transition_ms - elapsed_ms);

                        rr.used_texture = get_character_texture(ctype, CharacterAnimState::Running, 3);

                        motion.scale = PLAYER_SCALE;
                        motion.scale.x = std::abs(motion.scale.x) * idle_facing;
                    } else {
                        anim.running_transition_exit = false;
                        anim.running_transition_ms = 0.f;
                        anim.playing = false;
                        anim.frame = 0;
                        anim.timer_ms = 0.f;

                        rr.used_texture = get_character_texture(ctype, CharacterAnimState::Standing, 0);

                        motion.scale = PLAYER_SCALE;
                        motion.scale.x = std::abs(motion.scale.x) * idle_facing;
                    }
                } else {
                    if (is_yingxuan) {
                        if (!anim.running_last_frame) {
                            anim.running_last_frame = true;
                            anim.running_transition_exit = false;
                            anim.running_transition_ms = yingxuan_run_transition_ms;
                            anim.playing = false;
                            anim.frame = 0;
                            anim.timer_ms = 0.f;
                        }

                        if (anim.running_transition_ms > 0.f) {
                            anim.running_transition_ms = std::max(0.f, anim.running_transition_ms - elapsed_ms);
                            rr.used_texture = get_character_texture(ctype, CharacterAnimState::Running, 0);
                        } else {
                            reset_anim_if_changed(get_character_texture(ctype, CharacterAnimState::Running, 1), 2);
                            anim.playing = true;

                            float t = speed / anim.speed_for_max_fps;
                            t = std::clamp(t, 0.f, 1.f);

                            float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
                            float frame_ms = 1000.f / fps;
                            frame_ms *= yingxuan_run_loop_slowdown;

                            anim.timer_ms += elapsed_ms;
                            while (anim.timer_ms >= frame_ms) {
                                anim.timer_ms -= frame_ms;
                                anim.frame = (anim.frame + 1) % anim.frame_count;
                            }

                            rr.used_texture = (TEXTURE_ASSET_ID) ((int) anim.first_texture + anim.frame);
                        }
                    } else {
                        reset_anim_if_changed(get_character_texture(ctype, CharacterAnimState::Running, 0), 7);
                        anim.playing = true;

                        float t = speed / anim.speed_for_max_fps;
                        t = std::clamp(t, 0.f, 1.f);

                        float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
                        float frame_ms = 1000.f / fps;

                        anim.timer_ms += elapsed_ms;
                        while (anim.timer_ms >= frame_ms) {
                            anim.timer_ms -= frame_ms;
                            anim.frame = (anim.frame + 1) % anim.frame_count;
                        }

                        rr.used_texture = (TEXTURE_ASSET_ID) ((int) anim.first_texture + anim.frame);
                    }

                    motion.scale = RUN_SCALE;
                    motion.scale.x = std::abs(motion.scale.x) * run_facing;
                }
            }
        }
    }

    if (registry.inputs.has(player_entity)) {
        const vec2 mouse = registry.inputs.get(player_entity).mouse_screen;
        crosshair.update(mouse, camera_pos);
        aim_system.update(player_entity, camera_pos.x, camera_pos.y);
    }

    if (registry.inputs.has(player_entity)) {
        Input &input = registry.inputs.get(player_entity);
        input.left_clicked = false;
        input.right_clicked = false;
        input.space_pressed = false;
        input.key_O_pressed = false;
        input.key_1_pressed = false;
    }

    return true;
}

void WorldSystem::clamp_to_screen() {
    if (!registry.hitbox.has(player_entity)) return;

    Motion &motion = registry.motions.get(player_entity);
    Hitbox &collider = registry.hitbox.get(player_entity);

    float half_w = collider.size.x / 2.f;
    float half_h = collider.size.y / 2.f;

    motion.position.x = std::clamp(motion.position.x, half_w, (float) LEVEL_WIDTH_PX - half_w);
    motion.position.y = std::clamp(motion.position.y, half_h, (float) LEVEL_HEIGHT_PX - half_h);
}

void WorldSystem::update_enemy_spawners(float step_seconds) {
    if (!registry.motions.has(player_entity)) {
        return;
    }
    const Motion &player_motion = registry.motions.get(player_entity);
    const float no_spawn_radius = 5.f * PLATFORM_TILE_SIZE;
    for (Entity e: registry.enemy_spawners.entities) {
        if (!registry.enemy_spawners.has(e) || !registry.motions.has(e)) continue;

        EnemySpawner &spawner = registry.enemy_spawners.get(e);
        Motion &motion = registry.motions.get(e);

        if (!spawner.alive.empty()) {
            spawner.alive.erase(
                std::remove_if(spawner.alive.begin(), spawner.alive.end(),
                               [](Entity alive_e) {
                                   return !registry.enemies.has(alive_e) ||
                                          (registry.enemies.get(alive_e).state == EnemyState::Dead);
                               }),
                spawner.alive.end());
        }

        spawner.timer -= step_seconds;
        if (spawner.timer <= 0.f) {
            float dist_to_player = glm::distance(motion.position, player_motion.position);
            if (dist_to_player <= no_spawn_radius) {
                continue;
            }
            if ((int) spawner.alive.size() < spawner.max_alive) {
                Entity spawned = create_enemy(motion.position, spawner.type);
                spawner.alive.push_back(spawned);
            }
            spawner.timer = spawner.interval;
        }
    }
}

void WorldSystem::update_interactions(float dt) {
    if (!registry.motions.has(player_entity)) return;
    if (!registry.inputs.has(player_entity)) return;
    Motion &player_motion = registry.motions.get(player_entity);
    Input &player_input = registry.inputs.get(player_entity);

    for (Entity entity: registry.interactable.entities) {
        Interactable &interactable = registry.interactable.get(entity);
        Motion &target_motion = registry.motions.get(entity);

        float dist = glm::distance(player_motion.position, target_motion.position);
        interactable.in_range = (dist < interactable.range);

        if (interactable.in_range) {
            if (player_input.key_F_pressed) {
                if (registry.evacuationExit.has(entity)) {
                    EvacuationExit &exit = registry.evacuationExit.get(entity);
                    if (!exit.is_active && !exit.is_complete) {
                        exit.is_active = true;
                        exit.timer = exit.duration;
                        std::cout << "Evacuation started! 10s remaining..." << std::endl; //legacy test

                        if (audio_system) 
                        {
                            audio_system->play_sound("interact");
                        }
                    }
                }
                
                player_input.key_F_pressed = false;
            }
        }
    }

    // Update evacuation system
    if (evacuation_system.update(dt)) 
    {
        if (boss_ending_state == BossEndingState::AwaitingChoice) {
            start_boss_ending_sequence(false);
        } else {
            base_system.mark_stage_cleared(next_level_path);
            begin_stage_clear_screen();
        }
        return;
    }
}

void WorldSystem::begin_stage_clear_screen()
{
    stage_clear_system.begin(*this);
}

void WorldSystem::confirm_stage_clear_and_return()
{
    stage_clear_system.close();
    return_to_base_after_run();
}

void WorldSystem::on_mouse_scroll(double xoffset, double yoffset) {
    (void) xoffset;

    if (game_screen != GAME_SCREEN_ID::PLAYING_SCREEN)
        return;
    if (!registry.characterIdentities.has(player_entity))
        return;
    if (!registry.weaponStates.has(player_entity))
        return;

    CharacterType ctype = registry.characterIdentities.get(player_entity).type;
    if (ctype != CharacterType::Fence)
        return; // only for fence

    WeaponState &ws = registry.weaponStates.get(player_entity);

    int idx = static_cast<int>(ws.current);
    if (yoffset > 0.0) {
        idx = (idx + 1) % 3;
    } else if (yoffset < 0.0) {
        idx = (idx + 2) % 3;
    } else {
        return;
    }

    ws.current = static_cast<PrecisionWeaponType>(idx);

    if (audio_system) 
    {
        audio_system->play_sound("change_weapon");
    }

    switch (ws.current) 
    {
        case PrecisionWeaponType::Pistol:
            std::cout << "Weapon: Pistol" << std::endl;
            break;
        case PrecisionWeaponType::Shotgun:
            std::cout << "Weapon: Shotgun" << std::endl;
            break;
        case PrecisionWeaponType::Magnum:
            std::cout << "Weapon: Magnum" << std::endl;
            break;
    }
}

void WorldSystem::on_key(int key, int scancode, int action, int mods) {
    (void) scancode;
    (void) mods;

    if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        performance_debug_enabled = !performance_debug_enabled;
        std::cout << "Performance profiling: "
                << (performance_debug_enabled ? "ON" : "OFF") << std::endl;

        if (!performance_debug_enabled) {
            debug_print_performance_snapshot();
        }
    }

    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        debug_print_performance_snapshot();
    }

    if (key == GLFW_KEY_M && action == GLFW_PRESS) 
    {
        debug_print_registry_snapshot("manual key press");
    }

    if (game_screen == GAME_SCREEN_ID::STAGE_CLEAR_SCREEN)
    {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) 
        {
            confirm_stage_clear_and_return();
        }
        return;
    }

    if (game_screen == GAME_SCREEN_ID::BASE_SCREEN) 
    {
        const bool base_ui_busy =
            base_world_system.is_overlay_ui_open() ||
            backpack_system.is_open() ||
            (ui_system != nullptr && ui_system->is_base_inspect_open());

        if (base_return_confirm_visible) 
        {
            if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) 
            {
                base_return_confirm_visible = false;
                ui_system->hide_confirm_dialog();
            }
            return;
        }
        else
        {
            if (base_ui_busy) 
            {
                base_world_system.on_key(*this, key, action);
                return;
            }
            else
            {
                if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) 
                {
                    base_system.close_context();
                    refresh_base_ui();

                    base_return_confirm_visible = true;
                    ui_system->show_confirm_dialog(
                        GAME_SCREEN_ID::BASE_SCREEN,
                        "Return to start screen?",
                        BTN_BASE_RETURN_YES,
                        BTN_BASE_RETURN_NO);
                    return;
                }
            }
        }

        base_world_system.on_key(*this, key, action);
        return;

    }

    if (game_screen == GAME_SCREEN_ID::START_SCREEN)
    {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        {
            if (!start_quit_confirm_visible)
            {
                start_quit_confirm_visible = true;
                ui_system->show_confirm_dialog(
                    GAME_SCREEN_ID::START_SCREEN,
                    "Quit game?",
                    BTN_START_QUIT_YES,
                    BTN_START_QUIT_NO);
            }
            else
            {
                start_quit_confirm_visible = false;
                ui_system->hide_confirm_dialog();
            }
        }
        return;
    }

    if (game_screen == GAME_SCREEN_ID::LOAD_SCREEN)
    {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) 
        {
            if (overwrite_confirm_visible) 
            {
                overwrite_confirm_visible = false;
                ui_system->hide_overwrite_confirm();
            } 
            if (start_quit_confirm_visible) 
            {
                start_quit_confirm_visible = false;
                ui_system->hide_confirm_dialog();
            }
            else 
            {
                set_game_screen(GAME_SCREEN_ID::START_SCREEN);
            }
        }
        return;
    }

    if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
        backpack_system.toggle(player_entity);
        intput_block_frame = 1;
        clear_combat_input_latches();
        return;
    }

    if (backpack_system.is_open()) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            if (!backpack_system.handle_escape()) {
                backpack_system.close();
                intput_block_frame = 1;
                clear_combat_input_latches();
            }
        }
        return;
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) 
    {
        if (game_over)
        {
            if (tutorial_system.is_tutorial()) 
            {
                tutorial_system.end_tutorial();
                set_game_screen(GAME_SCREEN_ID::START_SCREEN);
                return;
            }

            if (registry.inventory.has(player_entity)) 
            {
                registry.inventory.get(player_entity).items.clear();
            }
            base_system.return_from_playing(player_entity);
            enter_base_screen();
            return;
        }

        if (!stage_quit_confirm_visible) 
        {
            stage_quit_confirm_visible = true;
            clear_combat_input_latches();

            if (window != nullptr) 
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }

            ui_system->show_confirm_dialog(
                GAME_SCREEN_ID::PLAYING_SCREEN,
                "Exit stage? You will lose all current resources.",
                BTN_STAGE_QUIT_YES,
                BTN_STAGE_QUIT_NO);
        }
        else
        {
            stage_quit_confirm_visible = false;
            ui_system->hide_confirm_dialog();
            if (window != nullptr) 
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
            }
        }
        return;
    }

    if (!registry.inputs.has(player_entity)) return;
    Input &input = registry.inputs.get(player_entity);

    if (key == GLFW_KEY_A) {
        input.left_pressed = (action != GLFW_RELEASE);
    }
    if (key == GLFW_KEY_D) {
        input.right_pressed = (action != GLFW_RELEASE);
    }

    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        input.space_pressed = true;
    }

    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        input.key_F_pressed = true;
    }

    if (key == GLFW_KEY_0 && action == GLFW_PRESS) {
        if (renderer != nullptr) {
            renderer->toggle_fps_counter();
        }
    }

    if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
        input.key_Q_pressed = true;
    }

    if (key == GLFW_KEY_E && action == GLFW_PRESS) {
        input.key_E_pressed = true;
    }

    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        input.key_R_pressed = true;
    }
    if (key == GLFW_KEY_O && action == GLFW_PRESS) {
        debug_show_enemy_paths = !debug_show_enemy_paths;
        input.key_O_pressed = true;
        if (debug_show_enemy_paths) {
            std::cout << "Enemy path debug: ON" << std::endl;
        } else {
            std::cout << "Enemy path debug: OFF" << std::endl;
        }
    }
    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        debug_show_enemy_vision = !debug_show_enemy_vision;
        if (debug_show_enemy_vision) {
            std::cout << "Enemy vision debug: ON" << std::endl;
        } else {
            std::cout << "Enemy vision debug: OFF" << std::endl;
        }
    }
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
        input.key_1_pressed = true;
    }

    if (key == GLFW_KEY_DELETE && action == GLFW_PRESS) {
        if (boss_system.has_active_fight()) {
            boss_system.enter_phase(BossPhase::Finalize);
            boss_system.enter_terminal_state();
        }
        return;
    }

    /*
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (tutorial_system.is_tutorial()) {
            tutorial_system.end_tutorial();
            set_game_screen(GAME_SCREEN_ID::START_SCREEN);
            return;
        }
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    */

    if (key == GLFW_KEY_LEFT_SHIFT && action == GLFW_PRESS) {
        input.key_shift_pressed = true;
    }
    if (key == GLFW_KEY_RIGHT_SHIFT && action == GLFW_PRESS) {
        input.key_shift_pressed = true;
    }

    //start screen esc to quit
    /*
    if (game_screen == GAME_SCREEN_ID::START_SCREEN) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        return;
    }
    */

    // Test talisman system:
    if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        if (talisman_sys.consume(player_entity, 1)) {
            std::cout << "[Talisman] consume 1 success\n";
        } else {
            std::cout << "[Talisman] consume failed\n";
        }
    }

    if (key == GLFW_KEY_Y && action == GLFW_PRESS) {
        talisman_sys.restore(player_entity, 1);
        std::cout << "[Talisman] restore 1\n";
    }
}

void WorldSystem::on_mouse_button(int button, int action, int mods) {
    (void) mods;

    if (game_screen == GAME_SCREEN_ID::BASE_SCREEN &&
        ui_system != nullptr &&
        ui_system->handle_base_inspect_mouse(button, action, mouse_pos)) {
        return;
    }

    // ui
    int clicked_option = -1;
    bool is_right_click = false;
    bool consumed = ui_system->on_mouse_button(button, action, mouse_pos, game_screen, clicked_option, is_right_click);
    (void) is_right_click;
    if (consumed) 
    {
        if (clicked_option == BTN_START_QUIT_YES) 
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            return;
        }

        if (clicked_option == BTN_START_QUIT_NO) 
        {
            start_quit_confirm_visible = false;
            ui_system->hide_confirm_dialog();
            return;
        }

        if (clicked_option == BTN_STAGE_QUIT_YES) 
        {
            stage_quit_confirm_visible = false;
            ui_system->hide_confirm_dialog();

            if (tutorial_system.is_tutorial()) 
            {
                tutorial_system.end_tutorial();
                set_game_screen(GAME_SCREEN_ID::START_SCREEN);
                return;
            }

            if (registry.inventory.has(player_entity)) 
            {
                registry.inventory.get(player_entity).items.clear();
            }
            base_system.return_from_playing(player_entity);
            enter_base_screen();
            return;
        }

        if (clicked_option == BTN_STAGE_QUIT_NO) 
        {
            stage_quit_confirm_visible = false;
            ui_system->hide_confirm_dialog();

            if (window != nullptr) 
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
            }
            return;
        }

        if (clicked_option == BTN_BASE_RETURN_YES) 
        {
            base_return_confirm_visible = false;
            ui_system->hide_confirm_dialog();
            set_game_screen(GAME_SCREEN_ID::START_SCREEN);
            return;
        }

        if (clicked_option == BTN_BASE_RETURN_NO) 
        {
            base_return_confirm_visible  = false;
            ui_system->hide_confirm_dialog();
            return;
        }

        if (clicked_option == BTN_STAGE_CLEAR_CONTINUE) 
        {
            confirm_stage_clear_and_return();
            return;
        }


        if (start_quit_confirm_visible || stage_quit_confirm_visible || base_return_confirm_visible) 
        {
            return;
        }

        //start sceen for now
        if (game_screen == GAME_SCREEN_ID::START_SCREEN) {
            if (clicked_option == 0) {
                pending_mode = LoadScreenMode::NewGame;
                set_game_screen(GAME_SCREEN_ID::LOAD_SCREEN);
                ui_system->create_load_screen(pending_mode);
            } else if (clicked_option == 1) {
                pending_mode = LoadScreenMode::LoadGame;
                set_game_screen(GAME_SCREEN_ID::LOAD_SCREEN);
                ui_system->create_load_screen(pending_mode);
            } else if (clicked_option == 2) {
                tutorial_system.start_tutorial();
                enter_playing();
            } else if (clicked_option == 3) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
        } else if (game_screen == GAME_SCREEN_ID::LOAD_SCREEN) {
            if (overwrite_confirm_visible) {
                if (clicked_option == 30) {
                    active_save_slot = pending_overwrite_slot;
                    overwrite_confirm_visible = false;
                    pending_overwrite_slot = -1;
                    if (pending_mode == LoadScreenMode::NewGame) {
                        base_system.init_new_game();
                        base_system.save_stash(save_system, active_save_slot);
                    } else {
                        base_system.load_stash(save_system, active_save_slot);
                        base_system.init_from_load();
                    }
                    enter_base_screen();
                    std::cout << "[SAVE] Overwrote slot " << active_save_slot << std::endl;
                } else if (clicked_option == 31) {
                    overwrite_confirm_visible = false;
                    pending_overwrite_slot = -1;
                    ui_system->hide_overwrite_confirm();
                }
                return;
            }

            if (clicked_option >= 11 && clicked_option <= 13) {
                int slot = clicked_option - 10;
                bool exists = SaveSystem::slot_exists(slot);

                if (pending_mode == LoadScreenMode::NewGame) {
                    if (!exists) {
                        active_save_slot = slot;
                        base_system.init_new_game();
                        base_system.save_stash(save_system, active_save_slot);
                        enter_base_screen();
                        std::cout << "[SAVE] New game saved to slot " << slot << std::endl;
                    } else {
                        pending_overwrite_slot = slot;
                        overwrite_confirm_visible = true;
                        ui_system->show_overwrite_confirm(slot);
                    }
                } else {
                    if (exists) {
                        active_save_slot = slot;
                        if (base_system.load_stash(save_system, slot)) {
                            base_system.init_from_load();
                            enter_base_screen();
                            std::cout << "[LOAD] Loaded slot " << slot << std::endl;
                        }
                    } else {
                        std::cout << "[LOAD] Slot " << slot << " is empty" << std::endl;
                    }
                }
            } else if (clicked_option == 20) {
                overwrite_confirm_visible = false;
                pending_overwrite_slot = -1;
                set_game_screen(GAME_SCREEN_ID::START_SCREEN);
            }
        }

        //base
        else if (game_screen == GAME_SCREEN_ID::BASE_SCREEN) {
            const bool left_press = (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS);
            const bool right_press = (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS);
            if (!left_press && !right_press) {
                return;
            }

            const BaseScreenMode base_mode = (ui_system != nullptr)
                                                 ? ui_system->get_base_mode()
                                                 : BaseScreenMode::Hidden;
            const bool legacy_full_base = (base_mode == BaseScreenMode::LegacyFullBase);
            const bool world_character_overlay = (base_mode == BaseScreenMode::WorldCharacterOverlay);
            const bool world_loadout_overlay = (base_mode == BaseScreenMode::WorldLoadoutOverlay);
            const bool world_shop_overlay = (base_mode == BaseScreenMode::WorldShopOverlay);

            if (base_mode == BaseScreenMode::Hidden) {
                return;
            }

            if (base_system.ctx_open) {
                if (left_press) {
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 603) {
                        bool equipSuccess = base_system.equip_loadout_skill_item(
                            base_system.ctx_slot,
                            base_system.ctx_is_stash);

                        if (equipSuccess)
                        {
                            if (audio_system) 
                            {
                                audio_system->play_sound("equip_skill");
                            }
                        }
                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 604) {
                        ItemId inspect_item = ItemId::ITEM_COUNT;
                        if (base_system.ctx_slot >= 0 &&
                            base_system.ctx_slot < SkillItemInventory::MAX_SKILL_ITEMS) {
                            const SkillItemSlot& slot = base_system.loadout_skill_items.slots[base_system.ctx_slot];
                            if (slot.occupied) {
                                inspect_item = slot.item_id;
                            }
                        }
                        base_system.close_context();
                        refresh_base_ui();
                        if (ui_system != nullptr && inspect_item != ItemId::ITEM_COUNT) {
                            ui_system->open_base_inspect(inspect_item);
                        }
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 605) {
                        if (base_system.selected_slot >= 0) {
                            bool equipSuccess = base_system.equip_loadout_skill_item(
                                base_system.selected_slot,
                                base_system.selected_is_stash,
                                base_system.ctx_slot);

                            if (equipSuccess)
                            {
                                if (audio_system) 
                                {
                                    audio_system->play_sound("equip_skill");
                                }
                            } 
                        }
                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 606) {
                        bool equipSuccess = base_system.unequip_loadout_skill_item(base_system.ctx_slot);
                        if (equipSuccess)
                        {
                            if (audio_system) 
                            {
                                audio_system->play_sound("equip_skill");
                            }
                        } 

                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 602) {
                        const ItemId inspect_item =
                                base_system.get_visible_item_id(base_system.ctx_is_stash, base_system.ctx_slot);
                        base_system.close_context();
                        refresh_base_ui();
                        if (ui_system != nullptr && inspect_item != ItemId::ITEM_COUNT) {
                            ui_system->open_base_inspect(inspect_item);
                        }
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 600) {
                        bool transSuccess = base_system.transfer_one(base_system.ctx_is_stash, base_system.ctx_slot);
                        if (transSuccess)
                        {
                            if (audio_system) 
                            {
                                audio_system->play_sound("equip");
                            }
                        }
                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    if ((legacy_full_base || world_loadout_overlay) && clicked_option == 601) {
                        bool transSuccess = base_system.transfer_all(base_system.ctx_is_stash, base_system.ctx_slot);
                        if (transSuccess)
                        {
                            if (audio_system) 
                            {
                                audio_system->play_sound("equip");
                            }
                        }
                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }

                    //Shop: buy/sell

                    // Shop inspect
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 760) {
                        const ItemId inspect_item = base_system.get_shop_item_id(base_system.ctx_slot);
                        base_system.close_context();
                        refresh_base_ui();
                        if (ui_system != nullptr && inspect_item != ItemId::ITEM_COUNT) {
                            ui_system->open_base_inspect(inspect_item);
                        }
                        return;
                    }
                    // Add 1
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 761) {
                        const bool success = base_system.buy_one(base_system.ctx_slot);
                        if (success && audio_system) 
                        {
                            audio_system->play_sound("trade");
                        }

                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    // Shop inventory inspect
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 762) {
                        const ItemId inspect_item =
                                base_system.get_visible_item_id(true, base_system.ctx_slot);
                        base_system.close_context();
                        refresh_base_ui();
                        if (ui_system != nullptr && inspect_item != ItemId::ITEM_COUNT) {
                            ui_system->open_base_inspect(inspect_item);
                        }
                        return;
                    }
                    // Sell 1
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 763) {
                        const bool success = base_system.sell_one(base_system.ctx_slot);
                        if (audio_system && success) 
                        {
                            audio_system->play_sound("trade");
                        }

                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    // Add 10
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 764) {
                        const bool success = base_system.buy_ten(base_system.ctx_slot);
                        if (audio_system && success) 
                        {
                            audio_system->play_sound("trade");
                        }

                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }
                    // Sell 10
                    if ((legacy_full_base || world_shop_overlay) && clicked_option == 765) {
                        const bool success =base_system.sell_ten(base_system.ctx_slot);
                        if (audio_system && success) 
                        {
                            audio_system->play_sound("trade");
                        }

                        base_system.close_context();
                        refresh_base_ui();
                        return;
                    }

                    base_system.close_context();
                } else if (right_press) {
                    base_system.close_context();
                }
            }

            if (left_press) {
                if (clicked_option == 902) {
                    if (legacy_full_base) {
                        set_game_screen(GAME_SCREEN_ID::START_SCREEN);
                    } else {
                        base_world_system.close_overlay_ui(*this);
                    }
                    return;
                } else if (legacy_full_base && clicked_option == 100) {
                    base_system.current_tab = BaseTab::Character;
                    base_system.clear_selection();
                    refresh_base_ui();
                    return;
                } else if (legacy_full_base && clicked_option == 101) {
                    base_system.current_tab = BaseTab::Shop;
                    base_system.clear_selection();
                    refresh_base_ui();
                    return;
                } else if (legacy_full_base && clicked_option == 102) {
                    base_system.current_tab = BaseTab::Loadout;
                    refresh_base_ui();
                    return;
                } else if ((legacy_full_base || world_character_overlay) && clicked_option == 110) {
                    base_system.cycle_character_page(-1);
                    refresh_base_ui();
                    return;
                } else if ((legacy_full_base || world_character_overlay) && clicked_option == 111) {
                    base_system.cycle_character_page(1);
                    refresh_base_ui();
                    return;
                } else if ((legacy_full_base || world_character_overlay) && clicked_option == 900) {
                    if (world_character_overlay && !base_system.has_loadout_items()) {
                        if (ui_system != nullptr) {
                            ui_system->show_base_center_message(
                                "Please loadout backpack before deploy", 2200.f);
                        }
                        return;
                    }

                    if (active_save_slot <= 0) {
                        std::cout << "[BASE] No save slot selected\n";
                        return;
                    }

                    if (!base_system.save_stash_only(save_system, active_save_slot)) {
                        std::cerr << "[SAVE] Failed to autosave before deploy\n";
                        return;
                    }
                    std::cout << "[SAVE] Auto-saved stash to slot " << active_save_slot << std::endl;
                    if (ui_system != nullptr) {
                        ui_system->clear_base_center_message();
                    }
                    if (world_character_overlay) {
                        base_world_system.close_overlay_ui(*this);
                    }
                    enter_playing();
                    return;
                } else if (legacy_full_base && clicked_option == 901) {
                    if (active_save_slot <= 0) {
                        std::cout << "[BASE] No save slot selected!" << std::endl;
                    } else {
                        if (base_system.save_stash(save_system, active_save_slot)) {
                            std::cout << "[SAVE] Saved stash to slot " << active_save_slot << std::endl;
                        } else {
                            std::cerr << "[SAVE] Failed to save" << std::endl;
                        }
                    }
                    return;
                }
            }

            if ((legacy_full_base || world_loadout_overlay) && base_system.current_tab == BaseTab::Loadout) {
                const bool skill_slot = (clicked_option >= 500 && clicked_option <= 502);
                const bool stash_slot = (clicked_option >= 510 && clicked_option <= 529);
                const bool backpack_slot = (clicked_option >= 550 && clicked_option <= 569);

                if (left_press) {
                    if (skill_slot) {
                        const int slot_index = clicked_option - 500;
                        const bool has_selected_item = base_system.selected_slot >= 0;

                        if (has_selected_item) {
                            if (base_system.equip_loadout_skill_item(
                                    base_system.selected_slot,
                                    base_system.selected_is_stash,
                                    slot_index)) 
                            {
                                if (audio_system) 
                                {
                                    audio_system->play_sound("equip_skill");
                                }
                                base_system.clear_selection();
                            }
                        } else {
                            if (base_system.unequip_loadout_skill_item(slot_index)) 
                            {
                                if (audio_system) 
                                {
                                    audio_system->play_sound("equip_skill");
                                }
                                base_system.clear_selection();
                            }
                        }
                    } else if (stash_slot) {
                        base_system.toggle_selection(clicked_option - 510, true);
                    } else if (backpack_slot) {
                        base_system.toggle_selection(clicked_option - 550, false);
                    } else {
                        base_system.clear_selection();
                    }
                    refresh_base_ui();
                    return;
                }

                if (right_press) {
                    return;
                }
            }

            // shop
            if ((legacy_full_base || world_shop_overlay) && base_system.current_tab == BaseTab::Shop) {
                const bool shop_slot = (clicked_option >= 700 && clicked_option <= 719);
                const bool stash_slot = (clicked_option >= 720 && clicked_option <= 739);

                if (left_press) {
                    if (shop_slot) base_system.toggle_selection(clicked_option - 700, false);
                    else if (stash_slot) base_system.toggle_selection(clicked_option - 720, true);
                    else base_system.clear_selection();
                    refresh_base_ui();
                    return;
                }

                if (right_press) {
                    return;
                }
            }
        }
        return;
    }

    if (backpack_system.is_open()) {
        backpack_system.on_mouse_button(button, action, mouse_pos);
        return;
    }

    //playing screen
    if (!registry.inputs.has(player_entity)) return;
    Input &input = registry.inputs.get(player_entity);

    // if (action == GLFW_PRESS) {
    //     if (button == GLFW_MOUSE_BUTTON_LEFT)  input.left_clicked  = true;
    //     if (button == GLFW_MOUSE_BUTTON_RIGHT) input.right_clicked = true;
    // }
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            input.left_down = true;
            input.left_clicked = true;
        } else if (action == GLFW_RELEASE) {
            input.left_down = false;
        }
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            input.right_down = true;
            input.right_clicked = true;
        } else if (action == GLFW_RELEASE) {
            input.right_down = false;
        }
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        input.right_down = (action != GLFW_RELEASE);
    }
}

void WorldSystem::on_mouse_move(double xpos, double ypos) {
    const float width_scale = SCREEN_WIDTH_PX > 0 ? (float) WINDOW_WIDTH_PX / (float) SCREEN_WIDTH_PX : 1.f;
    const float height_scale = SCREEN_HEIGHT_PX > 0 ? (float) WINDOW_HEIGHT_PX / (float) SCREEN_HEIGHT_PX : 1.f;
    const vec2 logical_mouse = {
        (float) xpos * width_scale,
        (float) ypos * height_scale
    };

    // ui hover
    mouse_pos = logical_mouse;
    ui_system->on_mouse_move(mouse_pos, game_screen);

    if (game_screen == GAME_SCREEN_ID::BASE_SCREEN &&
        ui_system != nullptr &&
        !ui_system->is_base_inspect_open() &&
        !ui_system->is_confirm_dialog_visible()) 
    {
        const BaseScreenMode base_mode = ui_system->get_base_mode();
        const bool hover_menu_enabled =
            (base_mode == BaseScreenMode::LegacyFullBase ||
             base_mode == BaseScreenMode::WorldLoadoutOverlay ||
             base_mode == BaseScreenMode::WorldShopOverlay) &&
            (base_system.current_tab == BaseTab::Loadout ||
             base_system.current_tab == BaseTab::Shop);

        if (hover_menu_enabled) {
            const BaseHoverTarget hover = ui_system->hit_test_base_hover(mouse_pos);
            bool ui_changed = false;

            if (hover.over_slot) {
                const bool same_context =
                    base_system.ctx_open &&
                    base_system.ctx_slot == hover.slot &&
                    base_system.ctx_is_stash == hover.is_stash &&
                    base_system.ctx_is_skill_slot == hover.is_skill_slot;

                if (!same_context) {
                    const bool opened = hover.is_skill_slot
                        ? base_system.open_hover_skill_slot_context(hover.slot)
                        : base_system.open_hover_context(hover.slot, hover.is_stash);
                    if (opened || base_system.ctx_open) {
                        ui_changed = true;
                    }
                }
            } else if (!hover.over_menu && base_system.ctx_open) {
                base_system.close_context();
                ui_changed = true;
            }

            if (ui_changed) {
                refresh_base_ui();
            }
        }
    }

    if (backpack_system.is_open()) {
        backpack_system.on_mouse_move(mouse_pos);
        return;
    }

    if (game_screen != GAME_SCREEN_ID::PLAYING_SCREEN) return;
    if (!registry.inputs.has(player_entity)) return;
    Input &input = registry.inputs.get(player_entity);
    input.mouse_screen = logical_mouse;
}

void WorldSystem::load_level_from_file(const std::string &path) {
    std::filesystem::path abs = std::filesystem::path(PROJECT_SOURCE_DIR) / path;
    std::ifstream fin(abs);
    if (!fin.is_open()) {
        std::cerr << "Failed to open level file: " << path << std::endl;
        tile_grid.clear();
        createGround();
        return;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(fin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back(); // Windows line endings
        if (!line.empty()) lines.push_back(line);
    }

    if (lines.empty()) {
        std::cerr << "Level file is empty: " << path << std::endl;
        tile_grid.clear();
        createGround();
        return;
    }

    int cols = (int) lines[0].size();
    int rows = (int) lines.size();
    LEVEL_WIDTH_PX = cols * PLATFORM_TILE_SIZE;
    LEVEL_HEIGHT_PX = rows * PLATFORM_TILE_SIZE;

    tile_grid.reset(cols, rows, PLATFORM_TILE_SIZE, {0.f, 0.f});
    enemy_ai_system.set_tile_grid(&tile_grid);

    const float tile = PLATFORM_TILE_SIZE;
    const bool is_base_map = (path == "data/levels/base.txt");
    const bool is_boss_map = (path == "data/levels/boss.txt");
    current_ground_texture = is_base_map ? TEXTURE_ASSET_ID::GROUND_BASE : TEXTURE_ASSET_ID::GROUND_1;

    bool found_spawn = false;
    bool found_boss_spawn = false;
    vec2 spawn_pos = {100.f, LEVEL_HEIGHT_PX - PLATFORM_TILE_SIZE - 60.f};
    vec2 boss_spawn_pos = spawn_pos;

    for (int r = 0; r < (int) lines.size(); r++) {
        const std::string &row = lines[r];
        for (int c = 0; c < (int) row.size(); c++) {
            char ch = row[c];

            float x = (c + 0.5f) * tile;
            float y = (r + 0.5f) * tile;

            if (ch == '#') {
                Entity e = createPlatformTile({x, y});
                platform_entities.push_back(e);
                tile_grid.set_blocked(c, r, true);
            } else if (ch == 'P') {
                spawn_pos = {x, y};
                found_spawn = true;
            } else if (ch == 'Z') {
                boss_spawn_pos = {x, y};
                found_boss_spawn = true;
            } else if (ch == 'M') {
                create_enemy({x, y}, EnemyType::Basic);
            } else if (ch == 'H') {
                create_enemy({x, y}, EnemyType::Heavy);
            } else if (ch == 'R') {
                create_enemy({x, y}, EnemyType::Ranged);
            } else if (ch == 'I') {
                create_enemy({x, y}, EnemyType::Elite);
            } else if (ch == 'S') {
                createEnemySpawner({x, y}, 10.f, EnemyType::Basic);
            } else if (ch == 'T') {
                createEnemySpawner({x, y}, 10.f, EnemyType::Heavy);
            } else if (ch == 'U') {
                createEnemySpawner({x, y}, 10.f, EnemyType::Ranged);
            } else if (ch == 'V') {
                createEnemySpawner({x, y}, 10.f, EnemyType::Elite);
            } else if (ch == 'E') {
                evacuation_system.createEvacuationExit({x, y});
            } else if (is_base_map && ch == 'G') 
            {
                base_world_system.create_portal({x, y-25.f}, "data/levels/level.txt", TEXTURE_ASSET_ID::GATE_LEVEL_1);
            } 
            else if (is_base_map && ch == 'J') 
            {
                base_world_system.create_portal({x, y-25.f}, "data/levels/level2.txt", TEXTURE_ASSET_ID::GATE_LEVEL_2);
            } 
            else if (is_base_map && ch == 'B') 
            {
                base_world_system.create_portal(
                    {x, y- 43.f},
                    "data/levels/boss.txt",
                    TEXTURE_ASSET_ID::GATE_BOSS,
                    1.5f,
                    "Press F to Enter Boss Fight");
            } else if (is_base_map && ch == 'C') {
                base_world_system.create_shop({x, y});
            } else if (ch == 'L') {
                base_world_system.create_stash({x, y});
            } else if (ch == '1') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_1);
            } else if (ch == '2') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_2);
            } else if (ch == '3') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_3);
            } else if (ch == '4') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_4);
            } else if (ch == '5') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_5);
            } else if (ch == '6') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_6);
            } else if (ch == '7') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_7);
            } else if (ch == '8') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_8);
            } else if (ch == '9') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_9);
            } else if (ch == '+') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_10);
            } else if (ch == '-') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_11);
            } else if (ch == '=') {
                createTutorialTrigger({x, y}, TEXTURE_ASSET_ID::PLAYER_TUTORIAL_12);
            }
        }
    }

    CharacterType spawn_character = CharacterType::Yingxuan;
    if (!tutorial_system.is_tutorial()) {
        spawn_character = base_system.selected_character;
        if (spawn_character != CharacterType::Fence &&
            spawn_character != CharacterType::Yingxuan) {
            spawn_character = CharacterType::Fence;
        }
    }
    player_entity = createPlayer(spawn_pos, spawn_character);

    if (!found_spawn) {
        std::cout << "No spawn point 'P' found in level file, using default spawn." << std::endl;
    }

    std::cout << "Loaded level: " << path << " (" << lines[0].size()
            << "x" << lines.size() << " tiles)" << std::endl;

    if (is_boss_map) {
        if (registry.health.has(player_entity)) {
            registry.health.get(player_entity).hp = 10000.f;
        }
        if (!registry.inventory.has(player_entity)) {
            registry.inventory.emplace(player_entity);
        }

        Inventory &inventory = registry.inventory.get(player_entity);
        ensure_item_quantity(inventory, ItemId::Ammo, 10000);
        ensure_item_quantity(base_system.run_backpack, ItemId::Ammo, 10000);

        if (registry.players.has(player_entity)) {
            Player &player = registry.players.get(player_entity);
            player.current_magic = 0;
            player.disable_auto_reload = false;
            player.reload_pending = false;
            player.reload_cd = 0.f;
            load_ammo_from_inventory(player_entity);
        }

        BossSpawnConfig boss_cfg{};
        vec2 anchor = found_boss_spawn ? boss_spawn_pos : (spawn_pos + vec2(300.f, 0.f));
        boss_cfg.father_position = anchor + vec2(0.f, -boss_cfg.father_hitbox.y * 0.5f);
        boss_cfg.core_position = anchor + vec2(120.f, -boss_cfg.core_hitbox.y * 0.5f - 10.f);
        boss_system.spawn_fight(boss_cfg);
        begin_boss_intro();
    }
}

void WorldSystem::set_game_screen(GAME_SCREEN_ID new_screen) {
    GAME_SCREEN_ID old_screen = game_screen;
    game_screen = new_screen;

    if (new_screen != GAME_SCREEN_ID::PLAYING_SCREEN) {
        HUDSystem::set_enabled(true);
    }

    if (old_screen == GAME_SCREEN_ID::PLAYING_SCREEN &&
        new_screen != GAME_SCREEN_ID::PLAYING_SCREEN) {
        crosshair.clear();
        container_break_system.clear();
        hit_flash_timer_ms = 0.f;
        execution_lock_ms = 0.f;
        if (!registry.screenStates.entities.empty()) {
            Entity screen = registry.screenStates.entities[0];
            if (registry.screenStates.has(screen)) {
                registry.screenStates.get(screen).vignette_factor = 0.f;
                registry.screenStates.get(screen).darken_screen_factor = 0.f;
            }
        }
    }

    if (window != nullptr) {
        const int cursor_mode = (new_screen == GAME_SCREEN_ID::PLAYING_SCREEN)
                                    ? GLFW_CURSOR_HIDDEN
                                    : GLFW_CURSOR_NORMAL;
        glfwSetInputMode(window, GLFW_CURSOR, cursor_mode);
    }

    ui_system->switch_screen_ui(old_screen, new_screen);
    bgm_system.sync_for_screen(game_screen, tutorial_system.is_tutorial(), next_level_path);
}

void WorldSystem::enter_playing() {
    stage_kill_count = 0;
    stage_elapsed_ms = 0.f;

    set_game_screen(GAME_SCREEN_ID::PLAYING_SCREEN);

    boss_animation_system.init();
    boss_system.init(&boss_animation_system);
    restart();
    if (!tutorial_system.is_tutorial()) {
        base_system.deploy_to_player(player_entity);
        recompute_player_stats(player_entity);
    }
    if (tutorial_system.is_tutorial()) {
        tutorial_system.apply_player_boost(player_entity);
        recompute_player_stats(player_entity);
    }
    if (registry.health.has(player_entity)) {
        Health &hp = registry.health.get(player_entity);
        hp.hp = hp.max_hp;
    }
    if (registry.yingxuanShields.has(player_entity)) {
        YingxuanShield& shield = registry.yingxuanShields.get(player_entity);
        shield.active = false;
        shield.remaining_ms = 0.f;
        shield.cooldown_remaining_ms = 0.f;
        shield.current_shield_hp = 0.f;
        if ((unsigned int) shield.visual_entity != 0) {
            if (registry.motions.has(shield.visual_entity) ||
                registry.renderRequests.has(shield.visual_entity)) {
                registry.remove_all_components_of(shield.visual_entity);
            }
            shield.visual_entity = Entity{};
        }
    }
    crosshair.init(window, {60.f, 60.f}, TEXTURE_ASSET_ID::CROSSHAIR_GREEN);
    aim_system.init(&crosshair);
    precision_shot_system.init();
    execution_system.init();
    container_break_system.init();
}

void WorldSystem::return_to_base_after_run() {
    if (tutorial_system.is_tutorial()) {
        tutorial_system.end_tutorial();
        set_game_screen(GAME_SCREEN_ID::START_SCREEN);
        return;
    }

    backpack_system.close(GAME_SCREEN_ID::PLAYING_SCREEN);
    clear_combat_input_latches();

    base_system.return_from_playing(player_entity);

    if (active_save_slot > 0 && !tutorial_system.should_disable_save()) {
        if (!base_system.save_stash_only(save_system, active_save_slot)) {
            std::cerr << "[SAVE] save failed\n";
        } else {
            std::cout << "[SAVE] saved to slot " << active_save_slot << "\n";
        }
    }

    enter_base_screen();
}

void WorldSystem::refresh_base_ui() {
    if (game_screen == GAME_SCREEN_ID::BASE_SCREEN) {
        base_world_system.sync_player_inventory(*this);
    }
    BaseScreenState state = base_system.build_state();
    if (base_world_system.is_character_ui_open()) {
        state.mode = BaseScreenMode::WorldCharacterOverlay;
        state.tab = BaseTab::Character;
    } else if (base_world_system.is_shop_ui_open()) {
        state.mode = BaseScreenMode::WorldShopOverlay;
        state.tab = BaseTab::Shop;
    } else if (base_world_system.is_loadout_ui_open()) {
        state.mode = BaseScreenMode::WorldLoadoutOverlay;
        state.tab = BaseTab::Loadout;
    } else {
        state.mode = BaseScreenMode::Hidden;
        ui_system->clear_base_center_message();
        ui_system->set_base_state(state);
        ui_system->clear_base_screen();
        return;
    }
    if (state.mode != BaseScreenMode::WorldCharacterOverlay) {
        ui_system->clear_base_center_message();
    }
    ui_system->set_base_state(state);
    ui_system->create_base_screen(state.tab);
}

void WorldSystem::enter_base_screen() {
    next_level_path = "data/levels/level.txt";
    set_game_screen(GAME_SCREEN_ID::BASE_SCREEN);

    if (!registry.canTrade.has(hall_merchant_entity)) {
        hall_merchant_entity = createHallMerchant();
    }
    base_system.set_hall_merchant(hall_merchant_entity);
    base_system.set_trading_system(&trading_sys);
    base_world_system.enter(*this);
}

void WorldSystem::clear_combat_input_latches() {
    if (!registry.inputs.has(player_entity)) return;
    Input &input = registry.inputs.get(player_entity);
    input.left_pressed = false;
    input.right_pressed = false;
    input.space_pressed = false;
    input.jump_just_pressed = false;
    input.left_clicked = false;
    input.right_clicked = false;
    input.left_down = false;
    input.right_down = false;
    input.key_E_pressed = false;
    input.key_Q_pressed = false;
    input.key_F_pressed = false;
    input.key_R_pressed = false;
    input.key_1_pressed = false;
    input.key_0_pressed = false;
}

Entity WorldSystem::createTutorialTrigger(vec2 position, TEXTURE_ASSET_ID prompt_texture) {
    Entity entity = Entity();

    Motion &motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.angle = 0.f;
    motion.scale = vec2(1.f, 1.f);

    Interactable &interactable = registry.interactable.emplace(entity);
    interactable.range = 140.f;

    TutorialTrigger &trigger = registry.tutorialTriggers.emplace(entity);
    trigger.prompt_texture = prompt_texture;
    const float tutorial_scale = (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_5) ? 1.0f : 1.4f;
    float target_width = 300.f * tutorial_scale;
    if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_1) {
        trigger.prompt_size = {target_width, target_width * 75.f / 638.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_2)
    {
        trigger.prompt_size = {target_width, target_width * 108.f / 638.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_3)
    {
        trigger.prompt_size = {target_width, target_width * 75.f / 639.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_4)
    {
        trigger.prompt_size = {target_width, target_width * 222.f / 639.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_5)
    {
        trigger.prompt_size = {target_width, target_width * 76.f / 639.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_6)
    {
        trigger.prompt_size = {target_width, target_width * 75.f / 638.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_7)
    {
        trigger.prompt_size = {target_width, target_width * 56.f / 760.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_8)
    {
        trigger.prompt_size = {target_width, target_width * 102.f / 639.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_9)
    {
        trigger.prompt_size = {target_width, target_width * 170.f / 760.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_10)
    {
        trigger.prompt_size = {target_width, target_width * 112.f / 760.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_11)
    {
        trigger.prompt_size = {target_width, target_width * 88.f / 760.f};
    }
    else if (prompt_texture == TEXTURE_ASSET_ID::PLAYER_TUTORIAL_12)
    {
        trigger.prompt_size = {target_width, target_width * 128.f / 760.f};
    }

    registry.renderRequests.insert(entity, {
                                       prompt_texture,
                                       EFFECT_ASSET_ID::TEXTURED,
                                       GEOMETRY_BUFFER_ID::SPRITE
                                   });

    return entity;
}

void WorldSystem::debug_print_registry_snapshot(const std::string& tag) {
    std::cout << "\n========== Registry Snapshot: " << tag << " ==========" << std::endl;

    std::cout << "players: " << registry.players.entities.size() << std::endl;
    std::cout << "enemies: " << registry.enemies.entities.size() << std::endl;
    std::cout << "enemy_spawners: " << registry.enemy_spawners.entities.size() << std::endl;

    std::cout << "projectiles: " << registry.projectiles.entities.size() << std::endl;
    std::cout << "enemyBullets: " << registry.enemyBullets.entities.size() << std::endl;

    std::cout << "itemComponents: " << registry.itemComponents.entities.size() << std::endl;
    std::cout << "destructibles: " << registry.destructibles.entities.size() << std::endl;
    std::cout << "tutorialTriggers: " << registry.tutorialTriggers.entities.size() << std::endl;
    std::cout << "enemyPaths: " << registry.enemyPaths.entities.size() << std::endl;

    std::cout << "motions: " << registry.motions.entities.size() << std::endl;
    std::cout << "renderRequests: " << registry.renderRequests.entities.size() << std::endl;
    std::cout << "spriteAnimations: " << registry.spriteAnimations.entities.size() << std::endl;

    std::cout << "uiComponents: " << registry.uiComponents.entities.size() << std::endl;
    std::cout << "uiTexts: " << registry.uiTexts.entities.size() << std::endl;
    std::cout << "uiTextButtons: " << registry.uiTextButtons.entities.size() << std::endl;

    std::cout << "platforms: " << registry.platforms.entities.size() << std::endl;
    std::cout << "tiles: " << registry.tiles.entities.size() << std::endl;
    std::cout << "polygonHitboxes: " << registry.polygonHitboxes.entities.size() << std::endl;

    std::cout << "bossFathers: " << registry.bossFathers.entities.size() << std::endl;
    std::cout << "bossChildCores: " << registry.bossChildCores.entities.size() << std::endl;
    std::cout << "bossTurrets: " << registry.bossTurrets.entities.size() << std::endl;
    std::cout << "bossUIElements: " << registry.bossUIElements.entities.size() << std::endl;

    std::cout << "background_entities vector: " << background_entities.size() << std::endl;
    std::cout << "platform_entities vector: " << platform_entities.size() << std::endl;
    std::cout << "enemy_path_debug_entities vector: " << enemy_path_debug_entities.size() << std::endl;
    std::cout << "enemy_vision_debug_entities vector: " << enemy_vision_debug_entities.size() << std::endl;

    std::cout << "=====================================================\n" << std::endl;
}

void WorldSystem::debug_print_performance_snapshot() {
    if (perf_accumulated_frames <= 0)
        return;

    std::cout << "\n========== Performance Snapshot ==========" << std::endl;
    std::cout << "frames sampled: " << perf_accumulated_frames << std::endl;
    std::cout << "avg total frame ms: " << (perf_world_ms_total / perf_accumulated_frames) << std::endl;
    std::cout << "avg enemy ms: " << (perf_enemy_ms_total / perf_accumulated_frames) << std::endl;
    std::cout << "avg pathfinding ms: " << (perf_path_ms_total / perf_accumulated_frames) << std::endl;
    std::cout << "avg boss ms: " << (perf_boss_ms_total / perf_accumulated_frames) << std::endl;
    std::cout << "avg physics+combat ms: " << (perf_physics_ms_total / perf_accumulated_frames) << std::endl;
    std::cout << "==========================================\n" << std::endl;
}


