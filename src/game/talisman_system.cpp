//
// Created by zekai on 2026/3/21.
//

#include "talisman_system.hpp"

#include <algorithm>
#include <iostream>

#include "registry.hpp"
#include "components.hpp"

void talisman_system::step(float elapsed_ms) {
    for (Entity entity : registry.talismanResources.entities) {
        if (!registry.talismanResources.has(entity)) {
            continue;
        }

        auto& talisman = registry.talismanResources.get(entity);

        if (talisman.current >= talisman.max) {
            talisman.regen_timer_ms = 0.f;
            continue;
        }

        talisman.regen_timer_ms += elapsed_ms;
        //std::cout << "[Talisman] regen -> " << talisman.current << std::endl;

        while (talisman.regen_timer_ms >= talisman.regen_interval_ms) {
            talisman.regen_timer_ms -= talisman.regen_interval_ms;

            if (talisman.current < talisman.max) {
                talisman.current++;
            }

            if (talisman.current >= talisman.max) {
                talisman.regen_timer_ms = 0.f;
                break;
            }
        }
    }
}

bool talisman_system::has_enough(Entity entity, int cost) const {
    if (!registry.talismanResources.has(entity)) {
        return false;
    }

    const auto& talisman = registry.talismanResources.get(entity);
    return talisman.current >= cost;
}

bool talisman_system::consume(Entity entity, int cost) const {
    if (!registry.talismanResources.has(entity)) {
        return false;
    }

    auto& talisman = registry.talismanResources.get(entity);
    if (talisman.current < cost) {
        return false;
    }

    talisman.current -= cost;
    talisman.regen_timer_ms = 0.f;

    std::cout << "[Talisman] current = " << talisman.current << std::endl;
    return true;
}

void talisman_system::restore(Entity entity, int amount) const {
    if (!registry.talismanResources.has(entity)) {
        return;
    }

    auto& talisman = registry.talismanResources.get(entity);
    talisman.current = std::min(talisman.current + amount, talisman.max);

    if (talisman.current >= talisman.max) {
        talisman.regen_timer_ms = 0.f;
    }
    std::cout << "[Talisman] current = " << talisman.current << std::endl;


}