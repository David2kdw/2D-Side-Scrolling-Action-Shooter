#include "game/decision_tree.hpp"

EnemyActionId DecisionTree::evaluate(const EnemyAIContext& ctx) const
{
    int idx = root_index;
    while (idx >= 0 && idx < (int)nodes.size()) {
        const DecisionNode& n = nodes[idx];
        if (n.type == DecisionNode::Type::Action) {
            return n.action;
        }
        bool result = n.condition ? n.condition(ctx) : false;
        idx = result ? n.true_index : n.false_index;
    }
    return EnemyActionId::Patrol;
}
