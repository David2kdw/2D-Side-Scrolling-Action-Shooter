#include "game/aim_system.hpp"
#include <cmath>

void AimSystem::init(CrosshairSystem* crosshair_ptr)
{
    init(crosshair_ptr, Config{});
}

void AimSystem::init(CrosshairSystem* crosshair_ptr, Config config)
{
    crosshair = crosshair_ptr;
    cfg = config;
}

float AimSystem::compute_mouse_facing(const Motion& motion, const Input& input, float cam_x, float cam_y) const
{
    // keep current facing by default
    float facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;

    vec2 mouse_world = vec2(cam_x, cam_y) + input.mouse_screen;
    float dx = mouse_world.x - motion.position.x;

    if (dx > cfg.dead_zone_px) facing = 1.f;
    else if (dx < -cfg.dead_zone_px) facing = -1.f;

    return facing;
}

void AimSystem::update(Entity player_entity, float cam_x, float cam_y)
{
    if (!registry.inputs.has(player_entity)) return;
    if (!registry.motions.has(player_entity)) return;
    if (!registry.renderRequests.has(player_entity)) return;

    Input& input = registry.inputs.get(player_entity);
    Motion& motion = registry.motions.get(player_entity);

    aiming = input.right_down;

    // Crosshair color swap
    if (crosshair) {
        crosshair->set_texture(aiming ? cfg.crosshair_red : cfg.crosshair_green);
    }

    if (!aiming) {
        // not aiming: do nothing else (let your existing idle/run animation decide textures)
        return;
    }

    // aiming scale (optional separate scale)
    float facing = compute_mouse_facing(motion, input, cam_x, cam_y);
    motion.scale.x = std::abs(motion.scale.x) * facing;

    CharacterType ctype = CharacterType::Prototype;
    if (registry.characterIdentities.has(player_entity))
        ctype = registry.characterIdentities.get(player_entity).type;
    
    motion.scale = get_character_base_scale(ctype, CharacterAnimState::Aiming, 0);
    motion.scale.x = std::abs(motion.scale.x) * facing;
}
