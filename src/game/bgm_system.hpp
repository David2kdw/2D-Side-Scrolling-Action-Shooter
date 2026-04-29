#pragma once

#include <string>

#include "game/components.hpp"

class AudioSystem;

class BgmSystem
{
public:
    void init(AudioSystem* audio);
    void sync_for_screen(GAME_SCREEN_ID screen, bool is_tutorial, const std::string& level_path, const BossPhase* boss_phase = nullptr);
    void stop();

private:
    std::string resolve_track_key(GAME_SCREEN_ID screen, bool is_tutorial, const std::string& level_path, const BossPhase* boss_phase) const;

    AudioSystem* audio_system = nullptr;
    std::string base_track_key = "base";
    std::string combat_track_key_level_1 = "level1";
    std::string combat_track_key_level_2 = "level2";
    std::string boss_track_key_1 = "boss_stage_1";
    std::string boss_track_key_2 = "boss_stage_1";
    std::string boss_track_key_3 = "boss_stage_3";
    std::string boss_track_key_fin = "boss_stage_fin";
    std::string tutorial_track_key = "tutorial";
    std::string intro_track_key = "intro";
    std::string load_track_key = "load";
};
