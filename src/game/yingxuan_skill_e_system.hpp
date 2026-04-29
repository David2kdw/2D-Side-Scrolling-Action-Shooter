//
// Created by zekai on 2026/3/21.
//

#pragma once

#include "game/registry.hpp"
#include "game/components.hpp"
#include "game/talisman_system.hpp"

class YingxuanSkillESystem {
public:
    YingxuanSkillESystem() = default;

    bool try_activate(Entity player);

    void step(float elapsed_ms);

    void absorb_damage(Entity player, float& damage);

    void force_end(Entity player);

    bool is_active(Entity player) const;
    bool is_on_cooldown(Entity player) const;

private:
    const talisman_system talisman_sys{};
    bool can_activate(Entity player) const;
    void activate(Entity player);
    void deactivate(Entity player);
};
