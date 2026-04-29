#pragma once

#include "engine/common/common.hpp"
#include <functional>
#include <vector>

enum class EnemyActionId {
    Attack,
    Chase,
    Retreat,
    Patrol,
    ChaseLastSeen
};

struct EnemyAIContext {
    bool in_vision = false;
    bool has_los = false;
    bool can_attack = false;
    bool should_retreat = false;
    bool has_last_seen = false;
};

struct DecisionTree {
    struct DecisionNode {
        enum class Type { Decision, Action } type = Type::Action;
        std::function<bool(const EnemyAIContext&)> condition;
        int true_index = -1;
        int false_index = -1;
        EnemyActionId action = EnemyActionId::Patrol;
    };

    int root_index = -1;
    std::vector<DecisionNode> nodes;

    EnemyActionId evaluate(const EnemyAIContext& ctx) const;
};
