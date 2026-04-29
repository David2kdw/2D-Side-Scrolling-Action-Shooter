#pragma once
#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "game/enemy.hpp"
#include "engine/audio/audio_system.hpp"

struct ExecutionConfig {
    float trigger_range_px = 120.f;
    vec2  dot_scale_px     = {60.f, 60.f};
    vec2  click_aabb_px    = {60.f, 60.f};

    float damage = 100.f;
    float launched_tag_ms = 300.f;

    float shock_radius_px = 90.f;      
    float main_knockback_speed = 520.f;
    float aoe_knockback_speed = 340.f;
    float knockback_ms = 500.f;
    float knockback_deceleration = 1200.f;

    float q_charge_gain_on_execution = 10.f;
};

struct ExecutionSystem {
    void init();
    bool step(float elapsed_ms, Entity player, float cam_x, float cam_y);
    bool is_click_on_marker(Entity player, float cam_x, float cam_y) const;
    void set_audio(AudioSystem* audio) { this->audio_system = audio; }

private:
    ExecutionConfig cfg;

    Entity marker = Entity{};
    bool marker_alive = false;

    void ensure_marker();
    void hide_marker();

    static bool point_in_aabb(vec2 p, vec2 center, vec2 size);

    void apply_execution_knockback(Entity enemy, float dir, float speed, bool kill_on_finish);
    void apply_execution_aoe(Entity player, Entity primary_enemy, float dir, bool kill_on_finish);

    void start_player_execution(Entity player, Entity enemy);
    void resolve_player_execution(Entity player, Entity enemy);

    AudioSystem* audio_system = nullptr;
};