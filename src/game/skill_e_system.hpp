#pragma once

#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "engine/audio/audio_system.hpp"

class SkillESystem {
public:
    struct Config {
        float default_cooldown_ms = 3000.f;

        TEXTURE_ASSET_ID effect_texture = TEXTURE_ASSET_ID::HIT_EFFECT;
        vec2 effect_scale = {120.f, 120.f};
        float effect_lifetime_ms = 200.f;
    };

    void init() { init(Config{}); }
    void init(Config cfg) { this->cfg = cfg; }

    void set_audio(AudioSystem* audio) { this->audio_system = audio; }

    void step(float elapsed_ms, Entity player);

private:
    Config cfg{};
    AudioSystem* audio_system = nullptr;

    void cast_skill(Entity player);
    void spawn_placeholder_fx(vec2 position) const;
    void start_cast(Entity player);
    void resolve_cast(Entity player);
    bool is_casting(Entity player) const;
};