#pragma once

#include "engine/common/common.hpp"
#include <vector>
#include <cmath>

struct TileCell {
    vec2 center = {0.f, 0.f};
    bool blocked = false;
};

struct TileGrid {
    int cols = 0;
    int rows = 0;
    float tile_size = 0.f;
    vec2 origin = {0.f, 0.f}; // top-left
    std::vector<TileCell> cells;

    void clear() {
        cols = 0;
        rows = 0;
        tile_size = 0.f;
        origin = {0.f, 0.f};
        cells.clear();
    }

    void reset(int new_cols, int new_rows, float new_tile_size, vec2 new_origin = {0.f, 0.f}) {
        cols = new_cols;
        rows = new_rows;
        tile_size = new_tile_size;
        origin = new_origin;
        cells.assign((size_t)cols * (size_t)rows, TileCell{});

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                TileCell& cell = cells[(size_t)r * (size_t)cols + (size_t)c];
                cell.center = tile_center(c, r);
                cell.blocked = false;
            }
        }
    }

    bool in_bounds(int c, int r) const {
        return c >= 0 && r >= 0 && c < cols && r < rows;
    }

    size_t index(int c, int r) const {
        return (size_t)r * (size_t)cols + (size_t)c;
    }

    TileCell* cell(int c, int r) {
        if (!in_bounds(c, r)) return nullptr;
        return &cells[index(c, r)];
    }

    const TileCell* cell(int c, int r) const {
        if (!in_bounds(c, r)) return nullptr;
        return &cells[index(c, r)];
    }

    void set_blocked(int c, int r, bool is_blocked) {
        TileCell* cptr = cell(c, r);
        if (cptr) cptr->blocked = is_blocked;
    }

    bool is_blocked(int c, int r) const {
        const TileCell* cptr = cell(c, r);
        return cptr ? cptr->blocked : true;
    }

    vec2 tile_center(int c, int r) const {
        return origin + vec2((c + 0.5f) * tile_size, (r + 0.5f) * tile_size);
    }

    bool world_to_tile(vec2 world, int& out_c, int& out_r) const {
        if (tile_size <= 0.f) return false;
        float local_x = world.x - origin.x;
        float local_y = world.y - origin.y;
        int c = (int)std::floor(local_x / tile_size);
        int r = (int)std::floor(local_y / tile_size);
        if (!in_bounds(c, r)) return false;
        out_c = c;
        out_r = r;
        return true;
    }

    vec2 tile_to_world(int c, int r) const {
        return tile_center(c, r);
    }
};
