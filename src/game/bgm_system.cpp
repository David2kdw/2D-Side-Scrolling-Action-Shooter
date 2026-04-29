#include "game/bgm_system.hpp"

#include "engine/audio/audio_system.hpp"

void BgmSystem::init(AudioSystem* audio)
{
    audio_system = audio;
}

void BgmSystem::sync_for_screen(GAME_SCREEN_ID screen, bool is_tutorial, const std::string& level_path, const BossPhase* boss_phase)
{
    if (audio_system == nullptr) 
    {
        return;
    }

    const std::string track_key = resolve_track_key(screen, is_tutorial, level_path, boss_phase);
    if (track_key.empty()) {
        audio_system->stop_music();
        return;
    }

    audio_system->play_music(track_key);
}

void BgmSystem::stop()
{
    if (audio_system != nullptr) {
        audio_system->stop_music();
    }
}

std::string BgmSystem::resolve_track_key(GAME_SCREEN_ID screen, bool is_tutorial, const std::string& level_path, const BossPhase* boss_phase) const
{
    if (screen == GAME_SCREEN_ID::PLAYING_SCREEN) 
    {
        if (is_tutorial) 
        {
            return tutorial_track_key;
        }
        else if (level_path == "data/levels/boss.txt") 
        {
            if (boss_phase == nullptr)
            {
                return "";
            }
            if (*boss_phase == BossPhase::Phase1)
            {
                return boss_track_key_1;
            }
            else if (*boss_phase == BossPhase::Phase2)
            {
                return boss_track_key_2;
            }
            else if (*boss_phase == BossPhase::Phase3)
            {
                return boss_track_key_3;
            }
            else
            {
                return boss_track_key_fin;
            }
        }
        else if (level_path == "data/levels/level.txt") 
        {
            return combat_track_key_level_1;
        }
        else if (level_path == "data/levels/level2.txt") 
        {
            return combat_track_key_level_2;
        }
        else
        {
            return "";
        }
    }
    else if (screen == GAME_SCREEN_ID::LOAD_SCREEN)
    {
        return load_track_key;
    }
    else if (screen == GAME_SCREEN_ID::BASE_SCREEN)
    {
        return base_track_key;
    }
    else if (screen == GAME_SCREEN_ID::START_SCREEN)
    {
        return intro_track_key;
    }
    else
    {
        return "";
    }
}
