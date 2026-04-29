#include "game/pollution_system.hpp"

#include "game/components.hpp"
#include "game/registry.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

void PollutionSystem::init(Entity entity)
{
    pollution_entity = entity;
}

void PollutionSystem::reset()
{
    log_timer = 0.f;
}

void PollutionSystem::step(float dt, Entity player_entity)
{
    if (!registry.pollutionStates.has(pollution_entity)) return;

    PollutionState& pollution = registry.pollutionStates.get(pollution_entity);
    const float pollution_rate = 100.f / 180.f;
    pollution.value = std::min(100.f, pollution.value + pollution_rate * dt);

    int bonus = 0; // temporarily disabled

    float dps = 0.f;

    log_timer += dt;
    if (log_timer >= 10.f) {
        log_timer = std::fmod(log_timer, 10.f);
        std::cout << "Pollution: " << (int)std::round(pollution.value)
                  << "%, spawner bonus: +" << bonus
                  << ", dps: " << dps << std::endl;
    }
}
