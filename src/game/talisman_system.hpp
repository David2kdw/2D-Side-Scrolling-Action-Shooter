//
// Created by zekai on 2026/3/21.
//

#pragma once

#include "engine/ecs/entity.hpp"

class talisman_system {
public:
    void step(float elapsed_ms);

    bool has_enough(Entity entity, int cost) const;
    bool consume(Entity entity, int cost) const;
    void restore(Entity entity, int amount) const;
};