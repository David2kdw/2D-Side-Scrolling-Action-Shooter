//
// Created by zekai on 2026/3/21.
//

#include "game/yingxuan_skill_e_system.hpp"

#include <algorithm>
#include "game/components.hpp"
#include "game/registry.hpp"

bool YingxuanSkillESystem::try_activate(Entity player) {
    if (!can_activate(player)) {
        return false;
    }

    if (!talisman_sys.consume(player, 1)) {
        return false;
    }

    activate(player);
    return true;
}

void YingxuanSkillESystem::step(float elapsed_ms) {
    auto& entities = registry.yingxuanShields.entities;

    for (Entity entity : entities) {
        if (!registry.yingxuanShields.has(entity)) {
            continue;
        }

        auto& shield = registry.yingxuanShields.get(entity);

        if (shield.cooldown_remaining_ms > 0.f) {
            shield.cooldown_remaining_ms -= elapsed_ms;
            shield.cooldown_remaining_ms = std::max(0.f, shield.cooldown_remaining_ms);
        }

        if (shield.active) {
            shield.remaining_ms -= elapsed_ms;

            if (shield.remaining_ms <= 0.f || shield.current_shield_hp <= 0.f) {
                deactivate(entity);
            }
        }
    }
}

void YingxuanSkillESystem::absorb_damage(Entity player, float& damage) {
    if (damage <= 0.f) {
        return;
    }

    if (!registry.yingxuanShields.has(player)) {
        return;
    }

    auto& shield = registry.yingxuanShields.get(player);

    if (!shield.active) {
        return;
    }

    if (shield.current_shield_hp <= 0.f) {
        deactivate(player);
        return;
    }

    const float absorbed = std::min(shield.current_shield_hp, damage);
    shield.current_shield_hp -= absorbed;
    damage -= absorbed;

    shield.current_shield_hp = std::max(0.f, shield.current_shield_hp);
    damage = std::max(0.f, damage);

    if (shield.current_shield_hp <= 0.f) {
        deactivate(player);
    }
}

void YingxuanSkillESystem::force_end(Entity player) {
    if (!registry.yingxuanShields.has(player)) {
        return;
    }

    deactivate(player);
}

bool YingxuanSkillESystem::is_active(Entity player) const {
    if (!registry.yingxuanShields.has(player)) {
        return false;
    }

    return registry.yingxuanShields.get(player).active;
}

bool YingxuanSkillESystem::is_on_cooldown(Entity player) const {
    if (!registry.yingxuanShields.has(player)) {
        return false;
    }

    return registry.yingxuanShields.get(player).cooldown_remaining_ms > 0.f;
}

bool YingxuanSkillESystem::can_activate(Entity player) const {
    if (!registry.yingxuanShields.has(player)) {
        return false;
    }
    if (!registry.players.has(player)) {
        return false;
    }

    auto& shield = registry.yingxuanShields.get(player);

    if (shield.active) {
        return false;
    }

    if (shield.cooldown_remaining_ms > 0.f) {
        return false;
    }

    if (!talisman_sys.has_enough(player, 1)) {
        return false;
    }

    return true;
}

void YingxuanSkillESystem::activate(Entity player) {
    auto& shield = registry.yingxuanShields.get(player);

    shield.active = true;
    shield.remaining_ms = shield.duration_ms;
    shield.current_shield_hp = shield.max_shield_hp;

    shield.cooldown_remaining_ms = shield.cooldown_ms;

    // 音效/动画切换放这1111111111111111111111111
}

void YingxuanSkillESystem::deactivate(Entity player) {
    auto& shield = registry.yingxuanShields.get(player);

    shield.active = false;
    shield.remaining_ms = 0.f;
    shield.current_shield_hp = 0.f;

}
