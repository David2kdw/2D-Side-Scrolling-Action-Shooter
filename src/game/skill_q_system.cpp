#include "game/skill_q_system.hpp"
#include <iostream>
#include <algorithm>

void SkillQSystem::step(float elapsed_ms, Entity player)
{
    (void)elapsed_ms;

    if (!registry.players.has(player) || !registry.inputs.has(player) || !registry.skill_q.has(player) || !registry.playerQSkillCasts.has(player))
        return;

    Input& input = registry.inputs.get(player);
    Skill_Q& skill = registry.skill_q.get(player);
    PlayerQSkillCast& cast = registry.playerQSkillCasts.get(player);

    if (cast.active)
    {
        cast.timer_ms -= elapsed_ms;

        if (registry.motions.has(player))
        {
            Motion& motion = registry.motions.get(player);
            motion.velocity.x = 0.f;
        }

        float elapsed_in_cast = cast.duration_ms - cast.timer_ms;
        int frame = (int) (elapsed_in_cast / cast.frame_time_ms);
        cast.frame = std::clamp(frame, 0, 2);

        if (cast.timer_ms <= 0.f)
        {
            cast.active = false;
            cast.timer_ms = 0.f;
            cast.frame = 2;

            resolve_cast(player);
            skill.current_charge = 0.f;
        }

        return;
    }
    else
    {
        if (!input.key_Q_pressed)
        return;

        input.key_Q_pressed = false;

        if (!(skill.current_charge >= skill.cast_cost)) {
            std::cout << "Q skill not ready: "
                    << skill.current_charge << " / "
                    << skill.cast_cost << std::endl;
            return;
        }

        start_cast(player);

        if (audio_system) 
        {
            audio_system->play_sound("q_skill_snap");
        }

        std::cout << "Q skill casting started!" << std::endl;
    }
}

void SkillQSystem::add_charge(Entity player, float amount)
{
    if (!registry.skill_q.has(player))
        return;

    Skill_Q& skill = registry.skill_q.get(player);
    skill.current_charge = std::clamp(skill.current_charge + amount, 0.f, skill.max_charge);
}

void SkillQSystem::start_cast(Entity player)
{
    if (!registry.playerQSkillCasts.has(player) || !registry.motions.has(player))
        return;

    PlayerQSkillCast& cast = registry.playerQSkillCasts.get(player);
    Motion& motion = registry.motions.get(player);

    cast.active = true;
    cast.timer_ms = cast.duration_ms;
    cast.frame = 0;
    cast.facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;

    motion.velocity = {0.f, motion.velocity.y};
}

void SkillQSystem::resolve_cast(Entity player)
{
    if (!registry.motions.has(player))
        return;

    if (audio_system) 
    {
        audio_system->play_sound("q_skill");
    }

    Motion& pm = registry.motions.get(player);
    spawn_placeholder_fx(pm.position);

    const float radius2 = cfg.radius_px * cfg.radius_px;
    bool hit_any_enemy = false;

    for (Entity e : registry.enemies.entities)
    {
        if (!registry.enemies.has(e) || !registry.motions.has(e))
            continue;

        Enemy& enemy = registry.enemies.get(e);
        if (enemy.state == EnemyState::Dead)
            continue;

        Motion& em = registry.motions.get(e);
        vec2 delta = em.position - pm.position;
        float dist2 = delta.x * delta.x + delta.y * delta.y;

        if (dist2 > radius2)
            continue;

        float dir = (em.position.x >= pm.position.x) ? 1.f : -1.f;
        apply_ultimate_to_enemy(player, e, dir);
        hit_any_enemy = true;
    }

    if (hit_any_enemy && audio_system) 
    {
        audio_system->play_sound("stun");
    }

    std::cout << "Q ultimate resolved!" << std::endl;
}

void SkillQSystem::apply_ultimate_to_enemy(Entity player, Entity enemy, float dir)
{
    (void)player;

    if (!registry.enemies.has(enemy) || !registry.motions.has(enemy))
        return;

    Enemy& ec = registry.enemies.get(enemy);
    if (ec.state == EnemyState::Dead)
        return;

    bool should_die_after_knockback = false;

    if (registry.health.has(enemy))
    {
        Health& hp = registry.health.get(enemy);
        hp.hp -= cfg.damage;
        if (hp.hp <= 0.f)
        {
            hp.hp = 0.f;
            should_die_after_knockback = true;
        }
    }

    if (registry.staggers.has(enemy))
    {
        Stagger& st = registry.staggers.get(enemy);
        st.in_stagger_stun = true;
        st.meter = 0.f;
        st.stunned_time = cfg.stun_duration;
    }

    ec.state = EnemyState::Stunned;

    if (!registry.executionKnockbacks.has(enemy))
        registry.executionKnockbacks.emplace(enemy);

    auto& kb = registry.executionKnockbacks.get(enemy);
    kb.velocity_x = dir * cfg.knockback_speed;
    kb.deceleration = cfg.knockback_deceleration;
    kb.ms_remaining = cfg.knockback_ms;
    kb.use_hit_texture = true;
    kb.kill_on_finish = should_die_after_knockback;

    Motion& em = registry.motions.get(enemy);
    em.velocity.x = kb.velocity_x;

    float facing = (dir >= 0.f) ? -1.f : 1.f;
    em.scale.x = std::abs(em.scale.x) * facing;
}


void SkillQSystem::spawn_placeholder_fx(vec2 position) const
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