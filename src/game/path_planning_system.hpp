#pragma once

#include "engine/common/common.hpp"
#include "game/tile_grid.hpp"

struct PathPlanningSystem {
    void update_paths(float dt, Entity player_entity, const TileGrid& tile_grid, bool debug_enabled);

    void clear_path_debug(std::vector<Entity>& debug_entities);
    void rebuild_path_debug(const TileGrid& tile_grid, std::vector<Entity>& debug_entities);
    void clear_vision_debug(std::vector<Entity>& debug_entities);
    void rebuild_vision_debug(const TileGrid& tile_grid, std::vector<Entity>& debug_entities);

private:
    int last_player_ground_c = 0;
    int last_player_ground_r = 0;
    bool has_last_player_ground = false;

    int last_debug_path_count = -1;
    int last_debug_enemy_count = -1;
};
