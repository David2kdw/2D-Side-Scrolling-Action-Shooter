#pragma once

#include <string>
#include <unordered_map>

#include "engine/common/common.hpp"
#include <SDL.h>
#include <SDL_mixer.h>

class AudioSystem
{
public:
    bool init();
    void cleanup();

    bool load_sound(const std::string& key, const std::string& filename);
    bool load_music(const std::string& key, const std::string& filename);
    void play_sound(const std::string& key, int loops = 0, int channel = -1);
    void play_music(const std::string& key, int loops = -1, int fade_in_ms = 500);
    void stop_music(int fade_out_ms = 300);
    const std::string& current_music_key() const { return active_music_key; }

private:
    std::unordered_map<std::string, Mix_Chunk*> sound_effects;
    std::unordered_map<std::string, Mix_Music*> music_tracks;
    std::string active_music_key;
    bool initialized = false;
};
