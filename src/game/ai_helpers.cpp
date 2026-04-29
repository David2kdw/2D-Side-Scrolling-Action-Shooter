#include "game/ai_helpers.hpp"

#include "game/astar_pathfinding.hpp"
#include "game/registry.hpp"
#include "game/tile_grid.hpp"
#include "game/physics_system.hpp"
#include <algorithm>
#include <cmath>

bool point_in_rect(vec2 p, float min_x, float max_x, float min_y, float max_y)
{
    return p.x >= min_x && p.x <= max_x && p.y >= min_y && p.y <= max_y;
}

bool segment_aabb_intersect(vec2 p0, vec2 p1, vec2 center, vec2 size)
{
    vec2 half = size * 0.5f;
    float min_x = center.x - half.x;
    float max_x = center.x + half.x;
    float min_y = center.y - half.y;
    float max_y = center.y + half.y;

    vec2 d = p1 - p0;
    float tmin = 0.f;
    float tmax = 1.f;

    if (std::abs(d.x) < 1e-6f) {
        if (p0.x < min_x || p0.x > max_x) return false;
    } else {
        float inv = 1.f / d.x;
        float t1 = (min_x - p0.x) * inv;
        float t2 = (max_x - p0.x) * inv;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) return false;
    }

    if (std::abs(d.y) < 1e-6f) {
        if (p0.y < min_y || p0.y > max_y) return false;
    } else {
        float inv = 1.f / d.y;
        float t1 = (min_y - p0.y) * inv;
        float t2 = (max_y - p0.y) * inv;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) return false;
    }

    return true;
}

bool has_line_of_sight(vec2 from, vec2 to)
{
    for (Entity plat_e : registry.platforms.entities) {
        if (!registry.hitbox.has(plat_e) || !registry.motions.has(plat_e)) continue;
        const Hitbox& hb = registry.hitbox.get(plat_e);
        const Motion& m = registry.motions.get(plat_e);
        if (segment_aabb_intersect(from, to, m.position, hb.size)) {
            return false;
        }
    }
    return true;
}

bool has_clearance(const TileGrid& grid, int c, int r, int clearance_tiles) {
    for (int i = 0; i < clearance_tiles; ++i) {
        int rr = r - i;
        if (!grid.in_bounds(c, rr)) return false;
        if (grid.is_blocked(c, rr)) return false;
    }
    return true;
}

bool is_grounded_tile(const TileGrid& grid, int c, int r, int clearance_tiles) {
    if (!grid.in_bounds(c, r)) return false;
    if (grid.is_blocked(c, r)) return false;
    int below_r = r + 1;
    if (!grid.in_bounds(c, below_r)) return false;
    if (!grid.is_blocked(c, below_r)) return false;
    return has_clearance(grid, c, r, clearance_tiles);
}

bool compute_patrol_movement(
    const TileGrid* grid,
    Entity e,
    Motion& em,
    Enemy& enemy,
    float& out_desired,
    bool& out_jump)
{
    out_desired = 0.f;
    out_jump = false;
    float dir = (enemy.patrol_dir >= 0.f) ? 1.f : -1.f;

    if (!grid || grid->tile_size <= 0.f || !registry.hitbox.has(e)) {
        if (wall_ahead(e, dir)) enemy.patrol_dir = -enemy.patrol_dir;
        out_desired = enemy.patrol_dir;
        return true;
    }

    const Hitbox& hb = registry.hitbox.get(e);
    vec2 feet = {em.position.x, em.position.y + hb.size.y * 0.5f - 1.f};
    int c = 0;
    int r = 0;
    if (!grid->world_to_tile(feet, c, r)) {
        out_desired = enemy.patrol_dir;
        return true;
    }

    const int clearance_tiles = std::max(1, enemy.clearance_tiles);
    int dc = (dir >= 0.f) ? 1 : -1;
    bool cliff_ahead = !is_grounded_tile(*grid, c + dc, r, clearance_tiles);
    if (wall_ahead(e, dir) || cliff_ahead) {
        enemy.patrol_dir = -enemy.patrol_dir;
    }
    out_desired = enemy.patrol_dir;
    return true;
}
