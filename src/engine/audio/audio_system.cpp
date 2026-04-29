#include "audio_system.hpp"
#include <iostream>

bool AudioSystem::init()
{
    if (SDL_Init(SDL_INIT_AUDIO) < 0)
    {
        std::cerr << "SDL audio init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
    {
        std::cerr << "SDL_mixer open audio failed: " << Mix_GetError() << std::endl;
        return false;
    }

    initialized = true;
    return true;
}

void AudioSystem::cleanup()
{
    if (initialized) {
        Mix_HaltMusic();
    }

    for (auto& [key, chunk] : sound_effects)
    {
        if (chunk)
            Mix_FreeChunk(chunk);
    }
    sound_effects.clear();

    for (auto& [key, music] : music_tracks)
    {
        if (music)
            Mix_FreeMusic(music);
    }
    music_tracks.clear();
    active_music_key.clear();

    if (initialized)
    {
        Mix_CloseAudio();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        initialized = false;
    }
}

bool AudioSystem::load_sound(const std::string& key, const std::string& filename)
{
    Mix_Chunk* chunk = Mix_LoadWAV(audio_path(filename).c_str());
    if (!chunk)
    {
        std::cerr << "Failed to load sound " << filename << ": " << Mix_GetError() << std::endl;
        return false;
    }

    sound_effects[key] = chunk;
    return true;
}

bool AudioSystem::load_music(const std::string& key, const std::string& filename)
{
    Mix_Music* music = Mix_LoadMUS(audio_path(filename).c_str());
    if (!music)
    {
        std::cerr << "Failed to load music " << filename << ": " << Mix_GetError() << std::endl;
        return false;
    }

    auto existing = music_tracks.find(key);
    if (existing != music_tracks.end() && existing->second)
    {
        Mix_FreeMusic(existing->second);
    }

    music_tracks[key] = music;
    return true;
}

void AudioSystem::play_sound(const std::string& key, int loops, int channel)
{
    auto it = sound_effects.find(key);
    if (it == sound_effects.end() || !it->second)
        return;

    Mix_PlayChannel(channel, it->second, loops);
}

void AudioSystem::play_music(const std::string& key, int loops, int fade_in_ms)
{
    auto it = music_tracks.find(key);
    if (it == music_tracks.end() || !it->second)
        return;

    if (active_music_key == key && Mix_PlayingMusic())
        return;

    if (Mix_PlayingMusic()) {
        Mix_HaltMusic();
    }

    int play_result = 0;
    if (fade_in_ms > 0) 
    {
        play_result = Mix_FadeInMusic(it->second, loops, fade_in_ms);
    } else 
    {
        play_result = Mix_PlayMusic(it->second, loops);
    }

    if (play_result == -1) {
        std::cerr << "Failed to play music " << key << ": " << Mix_GetError() << std::endl;
        return;
    }

    active_music_key = key;
}

void AudioSystem::stop_music(int fade_out_ms)
{
    if (!Mix_PlayingMusic()) {
        active_music_key.clear();
        return;
    }

    if (fade_out_ms > 0) {
        Mix_FadeOutMusic(fade_out_ms);
    } else {
        Mix_HaltMusic();
    }

    active_music_key.clear();
}
