#include "game/destructible_spawn_system.hpp"

#include "game/destructible.hpp"
#include "game/registry.hpp"
#include <algorithm>
#include <random>
#include <unordered_set>

namespace {
bool is_grounded_tile_simple(const TileGrid& grid, int c, int r)
{
    if (!grid.in_bounds(c, r)) return false;
    if (grid.is_blocked(c, r)) return false;
    int below = r + 1;
    if (!grid.in_bounds(c, below)) return false;
    if (!grid.is_blocked(c, below)) return false;
    return true;
}

bool has_clearance(const TileGrid& grid, int c, int r, int clearance_tiles)
{
    for (int i = 0; i < clearance_tiles; ++i) {
        int rr = r - i;
        if (!grid.in_bounds(c, rr)) return false;
        if (grid.is_blocked(c, rr)) return false;
    }
    return true;
}

std::vector<int> build_counts(const std::vector<DestructibleSpawnEntry>& entries, int total)
{
    std::vector<int> counts(entries.size(), 0);
    if (entries.empty() || total <= 0) return counts;
    float sum = 0.f;
    for (const auto& e : entries) sum += std::max(0.f, e.ratio);
    if (sum <= 0.f) return counts;

    int used = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        float share = entries[i].ratio / sum;
        counts[i] = (int)std::floor(share * total);
        used += counts[i];
    }

    int remaining = total - used;
    size_t idx = 0;
    while (remaining > 0 && !entries.empty()) {
        counts[idx % entries.size()] += 1;
        remaining--;
        idx++;
    }
    return counts;
}
}

void DestructibleSpawnSystem::init_defaults()
{
    spawn_table.clear();
    spawn_table.push_back({DestructibleType::WoodBox, 1.f});
}

void DestructibleSpawnSystem::spawn_random(int total, const TileGrid& grid)
{
    if (spawn_table.empty()) init_defaults();
    if (total <= 0) return;

    std::unordered_set<int> evac_tiles;
    evac_tiles.reserve(registry.evacuationExit.entities.size() * 2 + 1);
    for (Entity e : registry.evacuationExit.entities) {
        if (!registry.evacuationExit.has(e) || !registry.motions.has(e)) continue;
        const Motion& m = registry.motions.get(e);
        int c = 0;
        int r = 0;
        if (grid.world_to_tile(m.position, c, r)) {
            evac_tiles.insert(r * grid.cols + c);
        }
    }

    std::vector<vec2> candidates;
    candidates.reserve((size_t)grid.cols * (size_t)grid.rows);

    for (int r = 0; r < grid.rows; ++r) {
        for (int c = 0; c < grid.cols; ++c) {
            if (!is_grounded_tile_simple(grid, c, r)) continue;
            if (!has_clearance(grid, c, r, 3)) continue;
            if (!evac_tiles.empty()) {
                int key = r * grid.cols + c;
                if (evac_tiles.find(key) != evac_tiles.end()) continue;
            }
            vec2 pos = grid.tile_to_world(c, r);
            candidates.push_back(pos);
        }
    }

    if (candidates.empty()) return;

    static std::mt19937 rng{std::random_device{}()};
    std::shuffle(candidates.begin(), candidates.end(), rng);

    std::vector<int> counts = build_counts(spawn_table, total);
    size_t cursor = 0;

    for (size_t i = 0; i < spawn_table.size(); ++i) {
        for (int k = 0; k < counts[i]; ++k) {
            if (cursor >= candidates.size()) return;
            create_destructible(candidates[cursor], spawn_table[i].type);
            cursor++;
        }
    }
}
