#include "game/enemy_animation_system.hpp"
#include "game/enemy.hpp"
#include <cmath>
#include <algorithm>
#include "game/physics_system.hpp"
#include <iostream>

void EnemyAnimationSystem::step(float elapsed_ms)
{
    for (Entity e : registry.enemies.entities)
    {
        if (!registry.enemies.has(e) || !registry.motions.has(e) || !registry.renderRequests.has(e))
            continue;

        Enemy& enemy = registry.enemies.get(e);
        Motion& motion = registry.motions.get(e);
        RenderRequest& rr = registry.renderRequests.get(e);

        const EnemyVisuals& visuals = get_enemy_visuals(enemy.type);

        if (registry.executionLaunched.has(e))
        {
            rr.used_texture = TEXTURE_ASSET_ID::ENEMY_HIT;

            const vec2 SCALE  = vec2(100.f, 100.f);
            float dir =  (motion.scale.x >= 0.f) ? 1.f : -1.f;
            motion.scale.x = SCALE.x * dir;
            motion.scale.y = SCALE.y;

            if (registry.spriteAnimations.has(e)) {
                auto& anim = registry.spriteAnimations.get(e);
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }
            continue;
        }
        else if (registry.executionKnockbacks.has(e))
        {
            rr.used_texture = TEXTURE_ASSET_ID::ENEMY_HIT;

            const vec2 SCALE = vec2(100.f, 100.f);
            float dir = (motion.scale.x >= 0.f) ? 1.f : -1.f;
            motion.scale.x = SCALE.x * dir;
            motion.scale.y = SCALE.y;

            if (registry.spriteAnimations.has(e)) {
                auto& anim = registry.spriteAnimations.get(e);
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }
            continue;
        }
        else if (enemy.state == EnemyState::Dead) 
        {
            motion.scale = visuals.dead_scale;
            if (!enemy.death_pose_applied) {
                motion.position.y += std::abs(motion.scale.y) * visuals.dead_y_shift_factor;
                enemy.death_pose_applied = true;
            }

            rr.used_texture = visuals.dead;
            // Stop animation if present
            if (registry.spriteAnimations.has(e)) {
                auto& anim = registry.spriteAnimations.get(e);
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }
            continue;
        }
        else if (enemy.state == EnemyState::Stunned && registry.staggers.has(e)) {
            const Stagger& st = registry.staggers.get(e);

            if (registry.eliteEnemyStates.has(e) && registry.eliteEnemyStates.get(e).kneeling)
            {
                float dir = (motion.scale.x >= 0.f) ? 1.f : -1.f;
                motion.scale.x = visuals.stun_weak_scale.x * dir;
                motion.scale.y = visuals.stun_weak_scale.y;
                rr.used_texture = visuals.kneel;

                if (registry.spriteAnimations.has(e)) {
                    auto& anim = registry.spriteAnimations.get(e);
                    anim.playing = false;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;
                }
                continue;
            }

            if (st.in_stagger_stun) 
            {
                float dir =  (motion.scale.x >= 0.f) ? 1.f : -1.f;
                motion.scale.x = visuals.stun_weak_scale.x * dir;
                motion.scale.y = visuals.stun_weak_scale.y;
                rr.used_texture = visuals.stun_weak;
            } else 
            {
                float dir =  (motion.scale.x >= 0.f) ? 1.f : -1.f;
                motion.scale.x = visuals.stun_scale.x * dir;
                motion.scale.y = visuals.stun_scale.y;

                rr.used_texture = visuals.stun_hit;
            }

            // Freeze animation during stun
            if (registry.spriteAnimations.has(e)) {
                auto& anim = registry.spriteAnimations.get(e);
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }
            continue;
        }

        // Need animation component
        if (!registry.spriteAnimations.has(e)) 
        {
            rr.used_texture = visuals.running_first;
            continue;
        }

        SpriteAnimation& anim = registry.spriteAnimations.get(e);

        float speed = std::abs(motion.velocity.x);
        const float stop_threshold = 5.f;

        // Scales: adjust to your enemy sprites (tweak if needed)

        // Facing from movement direction
        float facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
        if (motion.velocity.x > 1.f) facing = 1.f;
        else if (motion.velocity.x < -1.f) facing = -1.f;

        if (speed < stop_threshold)
        {
            anim.playing = false;
            anim.frame = 0;
            anim.timer_ms = 0.f;

            rr.used_texture = visuals.standing;

            motion.scale = visuals.walk_scale;
            motion.scale.x = std::abs(motion.scale.x) * facing;
        }
        else
        {
            anim.playing = true;

            float t = speed / anim.speed_for_max_fps;
            t = std::clamp(t, 0.f, 1.f);

            float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
            float frame_ms = 1000.f / fps;

            anim.timer_ms += elapsed_ms;
            while (anim.timer_ms >= frame_ms) 
            {
                anim.timer_ms -= frame_ms;
                anim.frame = (anim.frame + 1) % anim.frame_count;
            }

            rr.used_texture = (TEXTURE_ASSET_ID)((int)anim.first_texture + anim.frame);

            motion.scale = visuals.walk_scale;
            motion.scale.x = std::abs(motion.scale.x) * facing;
        }
    }
}
