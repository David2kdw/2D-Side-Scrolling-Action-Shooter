#pragma once

#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "engine/audio/audio_system.hpp"

class SkillQSystem {
public:
    struct Config {
        TEXTURE_ASSET_ID effect_texture = TEXTURE_ASSET_ID::HIT_EFFECT;
        vec2 effect_scale = {160.f, 160.f};
        float effect_lifetime_ms = 350.f;

        float damage = 120.f;
        float radius_px = 220.f;
        float stun_duration = 4.0f;

        float knockback_speed = 520.f;
        float knockback_ms = 650.f;
        float knockback_deceleration = 1000.f;
    };

    void init() { init(Config{}); }
    void init(Config cfg) { this->cfg = cfg; }

    void step(float elapsed_ms, Entity player);

    void add_charge(Entity player, float amount);
    void set_audio(AudioSystem* audio) { this->audio_system = audio; }

private:
    Config cfg{};

    void start_cast(Entity player);
    void resolve_cast(Entity player);

    void apply_ultimate_to_enemy(Entity player, Entity enemy, float dir);
    
    void spawn_placeholder_fx(vec2 position) const;
    AudioSystem* audio_system = nullptr;
};