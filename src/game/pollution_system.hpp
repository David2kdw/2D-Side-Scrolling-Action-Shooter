#pragma once

#include "engine/common/common.hpp"

struct PollutionSystem {
    void init(Entity pollution_entity);
    void reset();
    void step(float dt, Entity player_entity);

private:
    Entity pollution_entity;
    float log_timer = 0.f;
};
