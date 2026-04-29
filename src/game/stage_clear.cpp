#include "game/stage_clear.hpp"

#include "game/world_system.hpp"
#include "game/ui_system.hpp"
#include "game/registry.hpp"
#include "engine/audio/audio_system.hpp"
#include "game/item.hpp"

void StageClearSystem::init(UISystem* ui, AudioSystem* audio)
{
    ui_system = ui;
    audio_system = audio;
}

void StageClearSystem::begin(WorldSystem& world)
{
    stageClearData = StageClear{};
    openOrNot = true;

    if (registry.inventory.has(world.player_entity)) 
    {
        Inventory& inv = registry.inventory.get(world.player_entity);
        stageClearData.holding_ammo = count_item(inv, ItemId::Ammo);
        stageClearData.holding_money = count_item(inv, ItemId::Gold);
        stageClearData.holding_pill = count_item(inv, ItemId::Pill);
    }

    if (registry.characterIdentities.has(world.player_entity)) 
    {
        stageClearData.portrait_character = registry.characterIdentities.get(world.player_entity).type;
    }
    stageClearData.killed_enemies = world.stage_kill_count;

    if (registry.pollutionStates.has(world.pollution_entity))
    {
        PollutionState& pollutionState = registry.pollutionStates.get(world.pollution_entity);
        stageClearData.pollution = pollutionState.value;
    }

    stageClearData.stage_time = world.stage_elapsed_ms / 1000.f;

    world.set_game_screen(GAME_SCREEN_ID::STAGE_CLEAR_SCREEN);

    if (ui_system != nullptr) 
    {
        ui_system->create_stage_clear_screen(stageClearData);
    }

    if (audio_system != nullptr) 
    {
        audio_system->play_music("stage_clear", 0);
    }
}

void StageClearSystem::close()
{
    openOrNot = false;
    stageClearData = StageClear{};
    if (ui_system != nullptr) 
    {
        ui_system->clear_stage_clear_screen();
    }
}