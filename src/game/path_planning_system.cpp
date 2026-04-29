#include "game/path_planning_system.hpp"

#include "game/astar_pathfinding.hpp"
#include "game/registry.hpp"
#include "game/physics_system.hpp"
#include <algorithm>
#include <iostream>

void PathPlanningSystem::update_paths(float dt, Entity player_entity, const TileGrid& tile_grid, bool debug_enabled)
{
    if (!registry.motions.has(player_entity)) return;
    if (!registry.hitbox.has(player_entity)) return;
    if (tile_grid.cols <= 0 || tile_grid.rows <= 0) return;

    const Motion& pm = registry.motions.get(player_entity);
    const Hitbox& ph = registry.hitbox.get(player_entity);
    bool player_grounded = is_on_ground(player_entity);

    int default_goal_c = 0;
    int default_goal_r = 0;
    if (player_grounded) {
        vec2 player_feet = {pm.position.x, pm.position.y + ph.size.y * 0.5f - 1.f};
        if (!tile_grid.world_to_tile(player_feet, default_goal_c, default_goal_r)) return;
        last_player_ground_c = default_goal_c;
        last_player_ground_r = default_goal_r;
        has_last_player_ground = true;
    } else {
        if (!tile_grid.world_to_tile(pm.position, default_goal_c, default_goal_r)) {
            if (!has_last_player_ground) return;
            default_goal_c = last_player_ground_c;
            default_goal_r = last_player_ground_r;
        }
    }

    int enemy_total = 0;
    int path_success = 0;

    for (Entity e : registry.enemies.entities) {
        if (!registry.enemies.has(e) || !registry.motions.has(e) || !registry.hitbox.has(e)) continue;
        const Enemy& enemy = registry.enemies.get(e);
        if (enemy.state == EnemyState::Idle || enemy.state == EnemyState::Dead) {
            EnemyPathState& state = registry.enemyPaths.has(e)
                ? registry.enemyPaths.get(e)
                : registry.enemyPaths.emplace(e);
            state.path = PathResult{};
            state.index = 0;
            state.recalc_timer = 0.f;
            continue;
        }
        enemy_total++;
        const Motion& em = registry.motions.get(e);
        const Hitbox& eh = registry.hitbox.get(e);

        EnemyPathState& state = registry.enemyPaths.has(e)
            ? registry.enemyPaths.get(e)
            : registry.enemyPaths.emplace(e);

        state.recalc_timer = std::max(0.f, state.recalc_timer - dt);

        bool on_ground = is_on_ground(e);
        bool stable_ground = on_ground && std::abs(em.velocity.y) < 1.f;
        if (stable_ground) {
            int ground_c = 0;
            int ground_r = 0;
            vec2 enemy_feet = {em.position.x, em.position.y + eh.size.y * 0.5f - 1.f};
            if (tile_grid.world_to_tile(enemy_feet, ground_c, ground_r)) {
                state.last_ground_c = ground_c;
                state.last_ground_r = ground_r;
                state.has_last_ground = true;
            }
        }

        bool needs_recalc = (state.recalc_timer <= 0.f) ||
                            (!state.path.success) ||
                            (state.index >= (int)state.path.steps.size());

        bool allow_recalc = true;

        if (needs_recalc && stable_ground && allow_recalc) {
            int goal_c = default_goal_c;
            int goal_r = default_goal_r;
            if (enemy.chasing_last_seen && enemy.has_last_seen_player) {
                int seen_c = 0;
                int seen_r = 0;
                if (tile_grid.world_to_tile(enemy.last_seen_player, seen_c, seen_r)) {
                    goal_c = seen_c;
                    goal_r = seen_r;
                }
            }
            int start_c = 0;
            int start_r = 0;
            vec2 enemy_feet = {em.position.x, em.position.y + eh.size.y * 0.5f - 1.f};
            if (!tile_grid.world_to_tile(enemy_feet, start_c, start_r)) {
                state.path = PathResult{};
                state.index = 0;
                state.recalc_timer = 0.35f;
                continue;
            }

            state.path = astar_find_path(tile_grid, enemy.type, start_c, start_r, goal_c, goal_r, std::max(1, enemy.clearance_tiles));
            if (state.path.success && state.path.steps.size() <= 1) {
                state.path = PathResult{};
            }
            state.index = 0;
            state.recalc_timer = 0.35f;
        } else if (needs_recalc && !stable_ground) {
            // Don't recalc while airborne; avoid changing path mid-jump
        }

        if (state.path.success) {
            path_success++;
        }
    }

    if (debug_enabled &&
        (path_success != last_debug_path_count || enemy_total != last_debug_enemy_count)) {
        std::cout << "Enemy path debug: " << path_success << "/" << enemy_total
                  << " paths found" << std::endl;
        last_debug_path_count = path_success;
        last_debug_enemy_count = enemy_total;
    }
}

void PathPlanningSystem::clear_path_debug(std::vector<Entity>& debug_entities)
{
    for (Entity e : debug_entities) {
        registry.remove_all_components_of(e);
    }
    debug_entities.clear();
}

void PathPlanningSystem::rebuild_path_debug(const TileGrid& tile_grid, std::vector<Entity>& debug_entities)
{
    clear_path_debug(debug_entities);

    if (registry.enemyPaths.entities.empty()) return;
    if (tile_grid.tile_size <= 0.f) return;

    const float s = tile_grid.tile_size * 0.6f;
    const vec3 walk_color = {0.2f, 1.0f, 0.2f};
    const vec3 jump_color = {1.0f, 0.6f, 0.1f};
    const vec3 drop_color = {0.2f, 0.6f, 1.0f};

    for (Entity e : registry.enemyPaths.entities) {
        if (!registry.enemyPaths.has(e)) continue;
        const EnemyPathState& state = registry.enemyPaths.get(e);
        const PathResult& path = state.path;
        if (!path.success) continue;

        for (const PathStep& step : path.steps) {
            if (!tile_grid.in_bounds(step.c, step.r)) continue;
            vec2 pos = tile_grid.tile_to_world(step.c, step.r);

            Entity d = Entity();
            Motion& m = registry.motions.emplace(d);
            m.position = pos;
            m.scale = {s, s};

            registry.renderRequests.insert(d, {
                TEXTURE_ASSET_ID::TEXTURE_COUNT,
                EFFECT_ASSET_ID::EGG,
                GEOMETRY_BUFFER_ID::DEBUG_LINE
            });

            vec3 color = walk_color;
            if (step.action == PathAction::Jump) color = jump_color;
            else if (step.action == PathAction::Drop) color = drop_color;
            registry.colors.emplace(d) = color;
            registry.debugComponents.emplace(d);
            debug_entities.push_back(d);
        }
    }
}

void PathPlanningSystem::clear_vision_debug(std::vector<Entity>& debug_entities)
{
    for (Entity e : debug_entities) {
        registry.remove_all_components_of(e);
    }
    debug_entities.clear();
}

void PathPlanningSystem::rebuild_vision_debug(const TileGrid& tile_grid, std::vector<Entity>& debug_entities)
{
    clear_vision_debug(debug_entities);

    float tile = (tile_grid.tile_size > 0.f) ? tile_grid.tile_size : PLATFORM_TILE_SIZE;
    float vision_w = 10.f * tile;
    float vision_h = 5.f * tile;
    const vec3 vision_color = {0.5f, 0.9f, 1.0f};

    for (Entity e : registry.enemies.entities) {
        if (!registry.enemies.has(e) || !registry.motions.has(e)) continue;
        const Motion& em = registry.motions.get(e);
        float facing = (em.scale.x >= 0.f) ? 1.f : -1.f;
        float forward = vision_w * 0.7f;
        float back = vision_w * 0.3f;

        float min_x = (facing >= 0.f) ? (em.position.x - back) : (em.position.x - forward);
        float max_x = (facing >= 0.f) ? (em.position.x + forward) : (em.position.x + back);
        float min_y = em.position.y - vision_h * 0.5f;
        float max_y = em.position.y + vision_h * 0.5f;

        vec2 center = { (min_x + max_x) * 0.5f, (min_y + max_y) * 0.5f };
        vec2 scale = { vision_w, vision_h };

        Entity d = Entity();
        Motion& m = registry.motions.emplace(d);
        m.position = center;
        m.scale = scale;

        registry.renderRequests.insert(d, {
            TEXTURE_ASSET_ID::TEXTURE_COUNT,
            EFFECT_ASSET_ID::EGG,
            GEOMETRY_BUFFER_ID::DEBUG_LINE
        });

        registry.colors.emplace(d) = vision_color;
        registry.debugComponents.emplace(d);
        debug_entities.push_back(d);
    }
}
