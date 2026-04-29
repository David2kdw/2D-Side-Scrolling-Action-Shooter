#include "game/collision_mesh.hpp"

#include <limits>
#include <cmath>
#include <algorithm>

static float dot2(const vec2& a, const vec2& b)
{
    return a.x * b.x + a.y * b.y;
}

static float length2_safe(const vec2& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

static vec2 normalize_safe(const vec2& v)
{
    float len = length2_safe(v);
    if (len <= EPS) 
        return vec2(0.f, 0.f);
    return v / len;
}

static void project_polygon_on_axis(const std::vector<vec2>& poly, const vec2& axis, float& out_min, float& out_max)
{
    float p = dot2(poly[0], axis);
    out_min = p;
    out_max = p;

    for (size_t i = 1; i < poly.size(); ++i) 
    {
        p = dot2(poly[i], axis);
        out_min = std::min(out_min, p);
        out_max = std::max(out_max, p);
    }
}

static void project_aabb_on_axis(vec2 box_center, vec2 box_size, const vec2& axis, float& out_min, float& out_max)
{
    vec2 half = box_size * 0.5f;

    vec2 corners[4] = 
    {
        box_center + vec2(-half.x, -half.y),
        box_center + vec2( half.x, -half.y),
        box_center + vec2( half.x,  half.y),
        box_center + vec2(-half.x,  half.y)
    };

    float p = dot2(corners[0], axis);
    out_min = p;
    out_max = p;

    for (int i = 1; i < 4; ++i) 
    {
        p = dot2(corners[i], axis);
        out_min = std::min(out_min, p);
        out_max = std::max(out_max, p);
    }
}

static vec2 compute_polygon_center(const std::vector<vec2>& poly)
{
    vec2 sum(0.f, 0.f);
    for (const vec2& p : poly) 
    {
        sum += p;
    }
    return sum / (float)poly.size();
}

// get the polygon pos in world
std::vector<vec2> get_world_polygon(const Motion& motion, const PolygonHitbox& poly)
{
    std::vector<vec2> out;
    out.reserve(poly.local_points.size());

    float flip_x = motion.scale.x < 0.f ? -1.f : 1.f;

    for (const vec2& p : poly.local_points) 
    {
        vec2 local = vec2(p.x * flip_x, p.y) + poly.offset;
        out.push_back(motion.position + local);
    }

    return out;
}

PolygonBounds compute_polygon_bounds(const std::vector<vec2>& poly)
{
    PolygonBounds bounds;
    bounds.min = poly[0];
    bounds.max = poly[0];

    for (size_t i = 1; i < poly.size(); ++i) 
    {
        bounds.min.x = std::min(bounds.min.x, poly[i].x);
        bounds.min.y = std::min(bounds.min.y, poly[i].y);
        bounds.max.x = std::max(bounds.max.x, poly[i].x);
        bounds.max.y = std::max(bounds.max.y, poly[i].y);
    }

    return bounds;
}

CollisionResult polygon_vs_aabb(const std::vector<vec2>& poly, vec2 box_center, vec2 box_size)
{
    CollisionResult result{};

    if (poly.size() < 3) 
    {
        return result;
    }

    std::vector<vec2> axes;
    axes.reserve(poly.size() + 2);

    // polygon edge normals
    for (size_t i = 0; i < poly.size(); ++i) 
    {
        vec2 a = poly[i];
        vec2 b = poly[(i + 1) % poly.size()];
        vec2 edge = b - a;
        vec2 axis = normalize_safe(vec2(-edge.y, edge.x));
        if (length2_safe(axis) > EPS) 
        {
            axes.push_back(axis);
        }
    }

    // AABB axes
    axes.push_back(vec2(1.f, 0.f));
    axes.push_back(vec2(0.f, 1.f));

    vec2 poly_center = compute_polygon_center(poly);

    float best_overlap = std::numeric_limits<float>::max();
    vec2 best_axis(0.f, 0.f);

    for (const vec2& axis_raw : axes) 
    {
        vec2 axis = normalize_safe(axis_raw);
        if (length2_safe(axis) <= EPS) 
        {
            continue;
        }

        float poly_min, poly_max;
        float box_min, box_max;
        project_polygon_on_axis(poly, axis, poly_min, poly_max);
        project_aabb_on_axis(box_center, box_size, axis, box_min, box_max);

        float overlap = std::min(poly_max, box_max) - std::max(poly_min, box_min);
        if (overlap <= 0.f) 
        {
            return result;
        }

        if (overlap < best_overlap) 
        {
            best_overlap = overlap;

            vec2 axis_dir = axis;
            vec2 to_poly = poly_center - box_center;
            if (dot2(to_poly, axis_dir) < 0.f) 
            {
                axis_dir = -axis_dir;
            }

            best_axis = axis_dir;
        }
    }

    result.collided = true;
    result.normal = best_axis;
    result.depth = best_overlap;
    return result;
}

static float cross2(const vec2& a, const vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

bool point_in_polygon(vec2 p, const std::vector<vec2>& poly)
{
    if (poly.size() < 3) return false;

    float sign = 0.f;

    for (size_t i = 0; i < poly.size(); ++i)
    {
        vec2 a = poly[i];
        vec2 b = poly[(i + 1) % poly.size()];
        vec2 edge = b - a;
        vec2 to_p = p - a;
        float c = cross2(edge, to_p);

        if (std::abs(c) <= EPS) 
            continue;

        if (sign == 0.f)
            sign = c;
        else if ((sign > 0.f && c < 0.f) || (sign < 0.f && c > 0.f))
            return false;
    }

    return true;
}

float distance_point_to_segment(vec2 p, vec2 a, vec2 b)
{
    vec2 ab = b - a;
    float ab_len2 = dot2(ab, ab);
    if (ab_len2 <= EPS) 
    {
        return length2_safe(p - a);
    }

    float t = dot2(p - a, ab) / ab_len2;
    t = std::max(0.f, std::min(1.f, t));

    vec2 closest = a + ab * t;
    return length2_safe(p - closest);
}

bool circle_vs_polygon(vec2 center, float radius, const std::vector<vec2>& poly)
{
    if (poly.size() < 3) return false;

    if (point_in_polygon(center, poly))
        return true;

    for (size_t i = 0; i < poly.size(); ++i)
    {
        vec2 a = poly[i];
        vec2 b = poly[(i + 1) % poly.size()];
        if (distance_point_to_segment(center, a, b) <= radius + EPS)
            return true;
    }

    return false;
}