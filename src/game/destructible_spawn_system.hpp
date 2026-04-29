#pragma once

#include "engine/common/common.hpp"
#include "game/tile_grid.hpp"
#include <vector>

#include "components.hpp"

struct DestructibleSpawnEntry {
    DestructibleType type = DestructibleType::WoodBox;
    float ratio = 1.f;
};

struct DestructibleSpawnSystem {
    void init_defaults();
    void spawn_random(int total, const TileGrid& grid);

private:
    std::vector<DestructibleSpawnEntry> spawn_table;
};
