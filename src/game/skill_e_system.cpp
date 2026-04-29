#include "game/skill_e_system.hpp"
#include <iostream>
#include <vector>
#include <algorithm>

void SkillESystem::step(float elapsed_ms, Entity player)
{
    if (!registry.players.has(player) || !registry.inputs.has(player) || !registry.skill_e.has(player))
        return;

    Skill_E& skill = registry.skill_e.get(player);
    Input& input = registry.inputs.get(player);
    PlayerESkillCast& cast = registry.playerESkillCasts.get(player);

    skill.remaining_cd_ms = std::max(0.f, skill.remaining_cd_ms - elapsed_ms);

    if (cast.active)
    {
        cast.timer_ms -= elapsed_ms;

        if (registry.motions.has(player))
        {
            Motion& motion = registry.motions.get(player);
            motion.velocity.x = 0.f;
        }

        // update animation frame
        float elapsed_in_cast = cast.duration_ms - cast.timer_ms;
        int frame = (int) (elapsed_in_cast / cast.frame_time_ms);
        cast.frame = std::clamp(frame, 0, 3);

        if (cast.timer_ms <= 0.f)
        {
            cast.active = false;
            cast.timer_ms = 0.f;
            cast.frame = 3;

            resolve_cast(player);

            // start cooldown only after the animation resolves
            skill.remaining_cd_ms = skill.cooldown_ms;
        }

        return;
    }
    else
    {
        // ----------------------------
        // Not casting: listen for input
        // ----------------------------
        if (!input.key_E_pressed)
            return;

        input.key_E_pressed = false;

        // cooling down
        if (skill.remaining_cd_ms > 0.f) {
            std::cout << "E skill is cooling down: " << skill.remaining_cd_ms << " ms remaining" << std::endl;
            return;
        }

        // no ammo loaded -> no conversion
        if (!registry.players.has(player))
            return;

        Player& p = registry.players.get(player);
        if (p.current_magic <= 0) {
            std::cout << "E skill failed: no loaded ammo to convert." << std::endl;
            return;
        }

        start_cast(player);
        

        if (audio_system) 
        {
            audio_system->play_sound("e_skill");
        }

        std::cout << "E skill casting started!" << std::endl;
    }
}

void SkillESystem::spawn_placeholder_fx(vec2 position) const
{
    Entity fx = Entity();

    Motion& motion = registry.motions.emplace(fx);
    motion.position = position;
    motion.scale = cfg.effect_scale;

    registry.renderRequests.insert(fx, {
        cfg.effect_texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    TimedDestroy& td = registry.timedDestroys.emplace(fx);
    td.ms_remaining = cfg.effect_lifetime_ms;
}

void SkillESystem::start_cast(Entity player)
{
    if (!registry.playerESkillCasts.has(player) || !registry.motions.has(player))
        return;

    PlayerESkillCast& cast = registry.playerESkillCasts.get(player);
    Motion& motion = registry.motions.get(player);

    cast.active = true;
    cast.timer_ms = cast.duration_ms;
    cast.frame = 0;
    cast.facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;

    motion.velocity = {0.f, motion.velocity.y};
}

void SkillESystem::resolve_cast(Entity player)
{
    if (!registry.players.has(player) || !registry.skill_q.has(player))
        return;

    Player& p = registry.players.get(player);
    Skill_Q& q = registry.skill_q.get(player);

    if (p.magic_capacity <= 0)
        return;

    int loaded_ammo = p.current_magic;
    if (loaded_ammo <= 0)
        return;

    float loaded_ratio = static_cast<float>(loaded_ammo) / static_cast<float>(p.magic_capacity);
    float gain_cap = q.max_charge * 0.5f;
    float gain = loaded_ratio * gain_cap;

    p.current_magic = 0;
    p.disable_auto_reload = true;
    q.current_charge = std::min(q.max_charge, q.current_charge + gain);

    if (registry.motions.has(player))
    {
        Motion& motion = registry.motions.get(player);
        spawn_placeholder_fx(motion.position);
    }

    std::cout << "E skill converted " << loaded_ammo
              << " ammo into " << gain
              << " Q charge." << std::endl;
}

bool SkillESystem::is_casting(Entity player) const
{
    if (!registry.playerESkillCasts.has(player))
        return false;

    return registry.playerESkillCasts.get(player).active;
}