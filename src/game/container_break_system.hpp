#pragma once
#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "game/destructible.hpp"
#include "engine/audio/audio_system.hpp"

struct ContainerBreakConfig {
    float trigger_range_px = 100.f;
    vec2  dot_scale_px     = {50.f, 50.f};
    vec2  click_aabb_px    = {60.f, 60.f};
    float instant_break_damage = 9999.f;
};

struct ContainerBreakSystem {
    void init();
    void clear();
    bool step(float elapsed_ms, Entity player, float cam_x, float cam_y);
    bool is_click_on_marker(Entity player, float cam_x, float cam_y) const;
    void set_audio(AudioSystem* audio) { this->audio_system = audio; }

private:
    ContainerBreakConfig cfg;

    Entity marker = Entity{};
    bool marker_alive = false;

    Entity pending_container = Entity{};
    Entity pending_player = Entity{};
    bool pending_break = false;

    void ensure_marker();
    void hide_marker();
    void start_player_container_break(Entity player, Entity container);

    static bool point_in_aabb(vec2 p, vec2 center, vec2 size);

    AudioSystem* audio_system = nullptr;
};
