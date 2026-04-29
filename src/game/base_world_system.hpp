#pragma once

#include "engine/common/common.hpp"
#include <string>
#include <vector>
#include "engine/common/player.hpp"
#include "engine/render/render_types.hpp"

class RenderSystem;
class WorldSystem;

class BaseWorldSystem {
    struct BasePortal {
        Entity entity = Entity::invalid();
        std::string target_level_path;
    };
    
public:

    BaseWorldSystem() = default;

    ~BaseWorldSystem() = default;

    void init(RenderSystem* renderer);

    void clear(WorldSystem& world);

    void enter(WorldSystem& world);

    bool step(WorldSystem& world, float elapsed_ms);

    void on_key(WorldSystem& world, int key, int action);

    Entity create_portal(
        vec2 position,
        const std::string& target_level_path,
        TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::GATE_LEVEL_1,
        float scale_multiplier = 1.f,
        const std::string& prompt_text = "Press F to Deploy");
    Entity create_stash(vec2 position);
    Entity create_shop(vec2 position);

    void close_overlay_ui(WorldSystem& world);
    void close_loadout_ui(WorldSystem& world) { close_overlay_ui(world); }
    bool is_character_ui_open() const { return character_ui_open; }
    bool is_loadout_ui_open() const { return loadout_ui_open; }
    bool is_shop_ui_open() const { return shop_ui_open; }
    bool is_overlay_ui_open() const { return character_ui_open || loadout_ui_open || shop_ui_open; }
    void sync_player_inventory(WorldSystem& world);
    void sync_run_backpack_from_player(WorldSystem& world);

private:

    RenderSystem* renderer = nullptr;

    std::vector<BasePortal> portals;
    Entity stash_entity = Entity::invalid();
    Entity shop_entity = Entity::invalid();
    bool character_ui_open = false;
    bool loadout_ui_open = false;
    bool shop_ui_open = false;
    bool space_was_down = false;
};
