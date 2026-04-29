#define SDL_MAIN_HANDLED
#define GL3W_IMPLEMENTATION
#include <gl3w.h>

#include <chrono>
#include <iostream>

#include "engine/render/render_system.hpp"
#include "engine/audio/audio_system.hpp"
#include "game/world_system.hpp"
#include "game/ui_system.hpp"
#include "game/components.hpp"

using Clock = std::chrono::high_resolution_clock;

int main()
{
    WorldSystem   world_system;
    RenderSystem  renderer_system;
    UISystem ui_system;
    AudioSystem audio_system;

    GLFWwindow* window = world_system.create_window();
    if (!window) {
        std::cerr << "ERROR: Failed to create window" << std::endl;
        return EXIT_FAILURE;
    }

    renderer_system.init(window);
    ui_system.init(&renderer_system);

    std::cout << "==================================\n";
    std::cout << "Platformer Game Started!\n";
    std::cout << "Controls:\n";
    std::cout << "  A/D    - Move left/right\n";
    std::cout << "  Space  - Jump\n";
    std::cout << "  Escape - Quit\n";
    std::cout << "==================================\n";

    if (!audio_system.init()) 
    {
        std::cerr << "ERROR: Failed to initialize audio system" << std::endl;
    }

    audio_system.load_sound("active", "active.wav");
    audio_system.load_sound("break_container", "break_container.wav");
    audio_system.load_sound("e_skill", "e_skill.wav");
    audio_system.load_sound("execution", "execution.wav");
    audio_system.load_sound("healing", "healing.wav");
    audio_system.load_sound("new_key_item", "New_Key_Item.wav");
    audio_system.load_sound("q_skill", "q_skill.wav");
    audio_system.load_sound("q_skill_snap", "q_skill_snap.wav");
    audio_system.load_sound("reloading", "reloading.wav");
    audio_system.load_sound("shooting_pistol", "shooting_pistol.wav");
    audio_system.load_sound("shooting_shotgun", "shooting_shotgun.wav");
    audio_system.load_sound("shooting_magnum", "shooting_magnum.wav");
    audio_system.load_sound("stun", "stun.wav");
    audio_system.load_sound("shooting_hipshot", "shooting_hipshot.wav");
    audio_system.load_sound("equip", "equip.wav");
    audio_system.load_sound("equip_skill", "equip_skill.wav");
    audio_system.load_sound("trade", "trade.wav");
    audio_system.load_sound("interact", "interact.wav");
    audio_system.load_sound("change_weapon", "change_weapon.wav");

    audio_system.load_sound("pickup_ammo", "pickup_ammo.wav");
    audio_system.load_sound("pickup_coin", "pickup_coin.wav");
    audio_system.load_sound("pickup_healing", "pickup_healing.wav");
    audio_system.load_sound("pickup_doc", "pickup_doc.wav");

    audio_system.load_music("bgm_default", "intro.wav");
    audio_system.load_music("intro", "intro.wav");
    audio_system.load_music("base", "base.wav");
    audio_system.load_music("load", "load.wav");
    audio_system.load_music("tutorial", "tutorial.wav");
    audio_system.load_music("stage_clear", "stage_clear.wav");
    audio_system.load_music("level1", "level1.wav");
    audio_system.load_music("level2", "level2.wav");
    audio_system.load_music("boss_stage_1", "boss_stage_1.wav");
    audio_system.load_music("boss_stage_3", "boss_stage_3.wav");
    audio_system.load_music("boss_stage_fin", "boss_stage_fin.wav");

    world_system.init(&renderer_system, &ui_system, &audio_system);

    auto t = Clock::now();
    while (!world_system.is_over()) {
        glfwPollEvents();

        auto now = Clock::now();
        float elapsed_ms = (float)(std::chrono::duration_cast<std::chrono::microseconds>(now - t)).count() / 1000.f;
        t = now;

        GAME_SCREEN_ID screen = world_system.get_game_screen();
        ui_system.step(elapsed_ms, screen);
        //if (screen == GAME_SCREEN_ID::PLAYING_SCREEN) {
        world_system.step(elapsed_ms);
        //}
        renderer_system.draw(screen);
    }
    
    audio_system.cleanup();

    return EXIT_SUCCESS;
}
