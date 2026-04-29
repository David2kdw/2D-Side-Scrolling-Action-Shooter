#pragma once

#include "engine/common/common.hpp"
#include "game/components.hpp"

struct CollisionResult 
{
    bool collided = false;
    vec2 normal = {0.f, 0.f};
    float depth = 0.f;
};

struct PolygonBounds 
{
    vec2 min = {0.f, 0.f};
    vec2 max = {0.f, 0.f};
};

std::vector<vec2> get_world_polygon(const Motion& motion, const PolygonHitbox& poly);

PolygonBounds compute_polygon_bounds(const std::vector<vec2>& poly);

CollisionResult polygon_vs_aabb(const std::vector<vec2>& poly,vec2 box_center,vec2 box_size);

bool point_in_polygon(vec2 p, const std::vector<vec2>& poly);

float distance_point_to_segment(vec2 p, vec2 a, vec2 b);

bool circle_vs_polygon(vec2 center, float radius, const std::vector<vec2>& poly);