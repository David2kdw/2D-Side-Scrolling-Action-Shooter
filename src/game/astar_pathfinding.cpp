#include "game/astar_pathfinding.hpp"

#include "engine/common/common.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace {
struct NodeRecord {
    int c = 0;
    int r = 0;
    float f = 0.f;
    float g = 0.f;
};

struct NodeCompare {
    bool operator()(const NodeRecord& a, const NodeRecord& b) const {
        return a.f > b.f;
    }
};

struct ParentInfo {
    int parent_index = -1;
    PathAction action = PathAction::Walk;
    int jump_dx = 0;
    int jump_dy = 0;
};

float heuristic(int c, int r, int gc, int gr) {
    return (float)(std::abs(c - gc) + std::abs(r - gr));
}

bool has_clearance(const TileGrid& grid, int c, int r, int clearance_tiles) {
    for (int i = 0; i < clearance_tiles; ++i) {
        int rr = r - i;
        if (!grid.in_bounds(c, rr)) return false;
        if (grid.is_blocked(c, rr)) return false;
    }
    return true;
}

bool is_grounded(const TileGrid& grid, int c, int r, int clearance_tiles) {
    if (!grid.in_bounds(c, r)) return false;
    if (grid.is_blocked(c, r)) return false;
    int below_r = r + 1;
    if (!grid.in_bounds(c, below_r)) return false;
    if (!grid.is_blocked(c, below_r)) return false;
    return has_clearance(grid, c, r, clearance_tiles);
}

bool find_grounded_below(const TileGrid& grid, int c, int r, int clearance_tiles, int& out_r) {
    if (c < 0 || c >= grid.cols) return false;
    for (int rr = r; rr < grid.rows; ++rr) {
        if (is_grounded(grid, c, rr, clearance_tiles)) {
            out_r = rr;
            return true;
        }
    }
    return false;
}

bool has_gap_between(const TileGrid& grid, int c0, int c1, int r, int clearance_tiles) {
    if (c0 == c1) return false;
    int dir = (c1 > c0) ? 1 : -1;
    for (int c = c0 + dir; c != c1; c += dir) {
        if (!is_grounded(grid, c, r, clearance_tiles)) {
            return true;
        }
    }
    return false;
}

bool has_pit_between(const TileGrid& grid, int c0, int c1, int r, int clearance_tiles) {
    if (c0 == c1) return false;
    int dir = (c1 > c0) ? 1 : -1;
    for (int c = c0 + dir; c != c1; c += dir) {
        if (grid.is_blocked(c, r)) {
            return false; // obstacle, not a pit
        }
        if (!is_grounded(grid, c, r, clearance_tiles)) {
            return true;
        }
    }
    return false;
}

bool has_obstacle_between(const TileGrid& grid, int c0, int c1, int top_r, int bottom_r) {
    if (c0 == c1) return false;
    int dir = (c1 > c0) ? 1 : -1;
    for (int c = c0 + dir; c != c1; c += dir) {
        for (int r = top_r; r <= bottom_r; ++r) {
            if (grid.in_bounds(c, r) && grid.is_blocked(c, r)) {
                return true;
            }
        }
    }
    return false;
}

bool find_drop_landing(const TileGrid& grid, int c, int start_r, int clearance_tiles, int& out_r) {
    if (c < 0 || c >= grid.cols) return false;
    for (int rr = start_r + 1; rr < grid.rows; ++rr) {
        if (is_grounded(grid, c, rr, clearance_tiles)) {
            out_r = rr;
            return true;
        }
    }
    return false;
}

void push_neighbor(
    std::vector<NodeRecord>& out,
    const TileGrid& grid,
    int c,
    int r,
    int clearance_tiles)
{
    if (!is_grounded(grid, c, r, clearance_tiles)) return;

    NodeRecord nr;
    nr.c = c;
    nr.r = r;
    out.push_back(nr);
}
}

JumpMetrics compute_jump_metrics(const EnemyMovementParams& params, float gravity, float tile_size)
{
    JumpMetrics m{};
    if (gravity <= 0.f || tile_size <= 0.f) return m;

    const float v = params.jump_force;
    m.max_jump_height_px = (v * v) / (2.f * gravity);
    m.max_air_time_s = (2.f * v) / gravity;
    m.max_horizontal_px = params.move_speed * m.max_air_time_s;
    m.max_jump_tiles = (int)std::floor(m.max_jump_height_px / tile_size + 1e-4f);
    m.max_dx_tiles = (int)std::floor(m.max_horizontal_px / tile_size + 1e-4f);
    m.max_jump_tiles = std::max(0, m.max_jump_tiles);
    m.max_dx_tiles = std::max(0, m.max_dx_tiles);
    return m;
}

PathResult astar_find_path(
    const TileGrid& grid,
    EnemyType type,
    int start_c,
    int start_r,
    int goal_c,
    int goal_r,
    int min_clearance_tiles)
{
    PathResult result{};
    if (grid.cols <= 0 || grid.rows <= 0) return result;

    const EnemyMovementParams params = get_enemy_movement_params(type);
    const JumpMetrics jump = compute_jump_metrics(params, GRAVITY, grid.tile_size);

    if (!is_grounded(grid, start_c, start_r, min_clearance_tiles)) {
        int snapped_r = -1;
        if (find_grounded_below(grid, start_c, start_r, min_clearance_tiles, snapped_r)) {
            start_r = snapped_r;
        } else {
            return result;
        }
    }
    if (!is_grounded(grid, goal_c, goal_r, min_clearance_tiles)) {
        int snapped_r = -1;
        if (find_grounded_below(grid, goal_c, goal_r, min_clearance_tiles, snapped_r)) {
            goal_r = snapped_r;
        } else {
            return result;
        }
    }

    const size_t total = (size_t)grid.cols * (size_t)grid.rows;
    std::vector<float> g_score(total, std::numeric_limits<float>::infinity());
    std::vector<bool> closed(total, false);
    std::vector<ParentInfo> parent(total);

    auto idx = [&](int c, int r) { return (int)grid.index(c, r); };

    std::priority_queue<NodeRecord, std::vector<NodeRecord>, NodeCompare> open;
    NodeRecord start{};
    start.c = start_c;
    start.r = start_r;
    start.g = 0.f;
    start.f = heuristic(start_c, start_r, goal_c, goal_r);
    open.push(start);
    g_score[idx(start_c, start_r)] = 0.f;

    std::vector<NodeRecord> neighbors;
    neighbors.reserve(64);

    while (!open.empty()) {
        NodeRecord current = open.top();
        open.pop();

        if (!is_grounded(grid, current.c, current.r, min_clearance_tiles)) {
            continue;
        }

        int current_index = idx(current.c, current.r);
        if (closed[current_index]) continue;
        closed[current_index] = true;

        if (current.c == goal_c && current.r == goal_r) {
            std::vector<int> path_indices;
            int cur_idx = current_index;
            while (cur_idx != -1) {
                path_indices.push_back(cur_idx);
                cur_idx = parent[cur_idx].parent_index;
            }
            std::reverse(path_indices.begin(), path_indices.end());

            std::vector<PathStep> steps;
            steps.reserve(path_indices.size());
            for (size_t i = 0; i < path_indices.size(); ++i) {
                int idx_i = path_indices[i];
                int r = idx_i / grid.cols;
                int c = idx_i - r * grid.cols;
                PathStep step{};
                step.c = c;
                step.r = r;
                if (i + 1 < path_indices.size()) {
                    const ParentInfo& child_parent = parent[path_indices[i + 1]];
                    step.action = child_parent.action;
                    step.jump_dx = child_parent.jump_dx;
                    step.jump_dy = child_parent.jump_dy;
                } else {
                    step.action = PathAction::Walk;
                    step.jump_dx = 0;
                    step.jump_dy = 0;
                }
                steps.push_back(step);
            }

            result.steps = std::move(steps);
            result.success = true;
            return result;
        }

        neighbors.clear();

        // Walk neighbors
        push_neighbor(neighbors, grid, current.c - 1, current.r, min_clearance_tiles);
        push_neighbor(neighbors, grid, current.c + 1, current.r, min_clearance_tiles);

        // Drop neighbors
        for (int dc : {-1, 1}) {
            int edge_c = current.c + dc;
            if (!grid.in_bounds(edge_c, current.r)) continue;
            if (!has_clearance(grid, edge_c, current.r, min_clearance_tiles)) continue;
            if (is_grounded(grid, edge_c, current.r, min_clearance_tiles)) continue;

            int land_r = -1;
            if (find_drop_landing(grid, edge_c, current.r, min_clearance_tiles, land_r)) {
                NodeRecord nr_rec;
                nr_rec.c = edge_c;
                nr_rec.r = land_r;
                neighbors.push_back(nr_rec);
            }
        }

        // Jump neighbors
        if (jump.max_jump_tiles > 0 && jump.max_dx_tiles > 0) {
            const int r_min = std::max(0, current.r - jump.max_jump_tiles);
            const int r_max = std::min(grid.rows - 1, current.r + jump.max_jump_tiles);

            for (int dc = -jump.max_dx_tiles; dc <= jump.max_dx_tiles; ++dc) {
                if (dc == 0) continue;
                int nc = current.c + dc;
                if (nc < 0 || nc >= grid.cols) continue;

                for (int nr = r_min; nr <= r_max; ++nr) {
                    if (nr > current.r) {
                        if (std::abs(dc) <= 1) continue; // adjacent downward should be Drop
                        if (!has_pit_between(grid, current.c, nc, current.r, min_clearance_tiles)) continue;
                    }
                    if (nr == current.r) {
                        if (std::abs(dc) <= 1) continue;
                        if (!has_pit_between(grid, current.c, nc, current.r, min_clearance_tiles)) continue;
                    }
                    if (nr < current.r && std::abs(dc) > 1) {
                        if (!has_pit_between(grid, current.c, nc, current.r, min_clearance_tiles)) continue;
                    }
                    if (std::abs(dc) > 1) {
                        int top_r = std::max(0, current.r - jump.max_jump_tiles);
                        int bottom_r = current.r - 1;
                        if (has_obstacle_between(grid, current.c, nc, top_r, bottom_r)) continue;
                    }
                    if (!is_grounded(grid, nc, nr, min_clearance_tiles)) continue;

                    NodeRecord nr_rec;
                    nr_rec.c = nc;
                    nr_rec.r = nr;
                    neighbors.push_back(nr_rec);
                }
            }
        }

        for (const NodeRecord& nb : neighbors) {
            int nidx = idx(nb.c, nb.r);
            if (closed[nidx]) continue;

            int dc = nb.c - current.c;
            int dr = nb.r - current.r;

            float step_cost = (std::abs(dc) + std::abs(dr) == 1) ? 1.f : 2.5f;
            if (dr > 0 && std::abs(dc) > 1) {
                step_cost = 4.0f;
            }
            float tentative_g = g_score[current_index] + step_cost;

            if (tentative_g < g_score[nidx]) {
                g_score[nidx] = tentative_g;
                parent[nidx].parent_index = current_index;
                PathAction action = (std::abs(dc) + std::abs(dr) == 1) ? PathAction::Walk : PathAction::Jump;
                if (dr > 0 && std::abs(dc) <= 1) {
                    action = PathAction::Drop;
                }
                parent[nidx].action = action;
                parent[nidx].jump_dx = dc;
                parent[nidx].jump_dy = dr;

                NodeRecord rec;
                rec.c = nb.c;
                rec.r = nb.r;
                rec.g = tentative_g;
                rec.f = tentative_g + heuristic(nb.c, nb.r, goal_c, goal_r);
                open.push(rec);
            }
        }
    }

    return result;
}
