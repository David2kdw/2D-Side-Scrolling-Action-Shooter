#pragma once

#include "engine/common/common.hpp"
#include "game/enemy.hpp"

struct TileGrid;

bool point_in_rect(vec2 p, float min_x, float max_x, float min_y, float max_y);
bool segment_aabb_intersect(vec2 p0, vec2 p1, vec2 center, vec2 size);
bool has_line_of_sight(vec2 from, vec2 to);

bool has_clearance(const TileGrid& grid, int c, int r, int clearance_tiles);
bool is_grounded_tile(const TileGrid& grid, int c, int r, int clearance_tiles);

bool compute_patrol_movement(
    const TileGrid* grid,
    Entity e,
    Motion& em,
    Enemy& enemy,
    float& out_desired,
    bool& out_jump);
