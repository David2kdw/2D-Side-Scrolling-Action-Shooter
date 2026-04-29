#pragma once

#include "engine/common/common.hpp"
#include "game/enemy.hpp"
#include "game/tile_grid.hpp"
#include "game/path_types.hpp"

struct JumpMetrics {
    int max_jump_tiles = 0;
    int max_dx_tiles = 0;
    float max_jump_height_px = 0.f;
    float max_air_time_s = 0.f;
    float max_horizontal_px = 0.f;
};

JumpMetrics compute_jump_metrics(const EnemyMovementParams& params, float gravity, float tile_size);

PathResult astar_find_path(
    const TileGrid& grid,
    EnemyType type,
    int start_c,
    int start_r,
    int goal_c,
    int goal_r,
    int min_clearance_tiles = 3);
