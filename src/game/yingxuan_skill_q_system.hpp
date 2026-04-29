#pragma once

#include "engine/common/common.hpp"
#include "engine/audio/audio_system.hpp"
#include "game/registry.hpp"
#include "game/talisman_system.hpp"

class yingxuan_skill_q_system {
public:
    void step(float elapsed_ms, Entity player);
    void set_audio(AudioSystem* audio) { audio_system = audio; }

private:
    const talisman_system talisman_sys{};
    void cast_sword_rain(Entity player);
    void spawn_single_sword(Entity player, vec2 center_pos);

    AudioSystem* audio_system = nullptr;
};
