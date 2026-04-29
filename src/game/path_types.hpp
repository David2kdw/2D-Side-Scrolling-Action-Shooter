#pragma once

#include "engine/common/common.hpp"
#include <vector>

enum class PathAction {
    Walk,
    Jump,
    Drop
};

struct PathStep {
    int c = 0;
    int r = 0;
    PathAction action = PathAction::Walk;
    int jump_dx = 0;
    int jump_dy = 0;
};

struct PathResult {
    bool success = false;
    std::vector<PathStep> steps;
};
