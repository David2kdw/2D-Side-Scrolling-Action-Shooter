#pragma once

#include "engine/common/common.hpp"
#include "game/registry.hpp"
#include "engine/audio/audio_system.hpp"

class BossSystem;

struct PhysicsSystem {
    void set_audio(AudioSystem* audio) { audio_system = audio; }
    void set_boss_system(BossSystem* boss) { boss_system = boss; }
    void step(float elapsed_ms);

private:
    AudioSystem* audio_system = nullptr;
    BossSystem* boss_system = nullptr;
};

bool aabb_overlap(vec2 pos1, vec2 size1, vec2 pos2, vec2 size2);
bool circle_aabb_overlap(vec2 c, float radius, vec2 aabb_center, vec2 aabb_size);
bool is_on_ground(Entity entity);
bool wall_ahead(Entity entity, float dir);
void resolve_platform_collisions(Entity entity);
