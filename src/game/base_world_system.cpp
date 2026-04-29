#include "game/base_world_system.hpp"

#include <algorithm>
#include <iostream>

#include "engine/common/player.hpp"
#include "game/item.hpp"
#include "game/registry.hpp"
#include "game/ui_system.hpp"
#include "game/world_system.hpp"

void BaseWorldSystem::init(RenderSystem* renderer_arg) {
    renderer = renderer_arg;
}

void BaseWorldSystem::sync_player_inventory(WorldSystem& world) {
    if (!registry.inventory.has(world.player_entity)) {
        registry.inventory.emplace(world.player_entity);
    }

    Inventory& inv = registry.inventory.get(world.player_entity);
    inv.items.clear();
    inv.capacity = world.base_system.loadout_capacity;

    for (const auto& item : world.base_system.run_backpack.items) {
        if (is_valid_item_id(item.id) && item.quantity > 0) {
            add_item(inv, item.id, item.quantity);
        }
    }

    if (!registry.skillItemInventories.has(world.player_entity)) {
        registry.skillItemInventories.emplace(world.player_entity);
    }
    registry.skillItemInventories.get(world.player_entity) = world.base_system.loadout_skill_items;
}

void BaseWorldSystem::sync_run_backpack_from_player(WorldSystem& world) {
    if (!registry.inventory.has(world.player_entity)) {
        world.base_system.run_backpack.items.clear();
        world.base_system.run_backpack.capacity = world.base_system.loadout_capacity;
        world.base_system.loadout_skill_items = SkillItemInventory{};
        return;
    }

    const Inventory& player_inv = registry.inventory.get(world.player_entity);
    Inventory& run_backpack = world.base_system.run_backpack;
    run_backpack.items.clear();
    run_backpack.capacity = world.base_system.loadout_capacity;

    for (const auto& item : player_inv.items) {
        if (is_valid_item_id(item.id) && item.quantity > 0) {
            add_item(run_backpack, item.id, item.quantity);
        }
    }

    if (registry.skillItemInventories.has(world.player_entity)) {
        world.base_system.loadout_skill_items =
            registry.skillItemInventories.get(world.player_entity);
    }
}

void BaseWorldSystem::clear(WorldSystem& world) {
    for (const BasePortal& portal : portals) {
        if (registry.renderRequests.has(portal.entity) ||
            registry.interactable.has(portal.entity) ||
            registry.motions.has(portal.entity)) {
            registry.remove_all_components_of(portal.entity);
        }
    }
    portals.clear();
    if (registry.renderRequests.has(stash_entity)) {
        registry.remove_all_components_of(stash_entity);
    }
    if (registry.renderRequests.has(shop_entity)) {
        registry.remove_all_components_of(shop_entity);
    }
    world.backpack_system.close(GAME_SCREEN_ID::BASE_SCREEN);
    if (world.ui_system != nullptr) {
        world.ui_system->clear_base_screen();
    }
    stash_entity = Entity::invalid();
    shop_entity = Entity::invalid();
    character_ui_open = false;
    loadout_ui_open = false;
    shop_ui_open = false;
    space_was_down = false;
}

Entity BaseWorldSystem::create_portal(
    vec2 position,
    const std::string& target_level_path, TEXTURE_ASSET_ID texture,
    float scale_multiplier,
    const std::string& prompt_text) {
    Entity entity = Entity();

    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.position.y ;
    motion.scale = vec2(100.f, 100.f) * scale_multiplier;

    Interactable& interactable = registry.interactable.emplace(entity);
    interactable.range = 120.f;
    interactable.prompt_text = prompt_text;

    registry.renderRequests.insert(entity, {
        texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    portals.push_back({entity, target_level_path});
    return entity;
}

Entity BaseWorldSystem::create_stash(vec2 position) {
    Entity entity = Entity();

    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.position.y -= 50.f;
    motion.angle = 0.f;
    motion.scale = vec2(300.f, 225.f);

    Interactable& interactable = registry.interactable.emplace(entity);
    interactable.range = 110.f;
    interactable.prompt_text = "Press F to Open Loadout";

    registry.renderRequests.insert(entity, {
        TEXTURE_ASSET_ID::WAREHOUSE,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    stash_entity = entity;
    return entity;
}

Entity BaseWorldSystem::create_shop(vec2 position) {
    Entity entity = Entity();

    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.position.y -= 60.f;
    motion.angle = 0;
    motion.scale = vec2(300.f, 225.f);

    Interactable& interactable = registry.interactable.emplace(entity);
    interactable.range = 120.f;
    interactable.prompt_text = "Press F to Open Shop";

    registry.renderRequests.insert(entity, {
        TEXTURE_ASSET_ID::TRADE,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    shop_entity = entity;
    return entity;
}

void BaseWorldSystem::close_overlay_ui(WorldSystem& world) {
    if (!is_overlay_ui_open()) {
        return;
    }

    character_ui_open = false;
    loadout_ui_open = false;
    shop_ui_open = false;
    world.base_system.current_tab = BaseTab::Character;
    world.base_system.close_context();
    world.base_system.clear_selection();
    sync_player_inventory(world);
    if (world.ui_system != nullptr) {
        world.ui_system->clear_base_center_message();
        world.ui_system->clear_base_screen();
    }
    if (registry.interactable.has(stash_entity)) {
        registry.interactable.get(stash_entity).in_range = false;
    }
    if (registry.interactable.has(shop_entity)) {
        registry.interactable.get(shop_entity).in_range = false;
    }
    for (const BasePortal& portal : portals) {
        if (registry.interactable.has(portal.entity)) {
            registry.interactable.get(portal.entity).in_range = false;
        }
    }
    if (registry.inputs.has(world.player_entity)) {
        Input& input = registry.inputs.get(world.player_entity);
        input.left_pressed = false;
        input.right_pressed = false;
        input.space_pressed = false;
        input.jump_just_pressed = false;
        input.key_E_pressed = false;
        input.key_Q_pressed = false;
        input.key_F_pressed = false;
        input.key_R_pressed = false;
        input.key_shift_pressed = false;
        input.key_O_pressed = false;
        input.key_1_pressed = false;
        input.key_0_pressed = false;
        input.left_clicked = false;
        input.right_clicked = false;
        input.left_down = false;
        input.right_down = false;
    }
}

void BaseWorldSystem::enter(WorldSystem& world) {
    std::cout << "Initializing Base..." << std::endl;

    if (registry.renderRequests.has(world.game_over_ui)) {
        registry.remove_all_components_of(world.game_over_ui);
    }
    world.game_over = false;
    world.camera_initialized = false;
    world.camera_pos = {0.f, 0.f};
    world.hit_flash_timer_ms = 0.f;
    world.last_player_hp = -1.f;
    world.pollution_system.reset();
    world.backpack_system.close(GAME_SCREEN_ID::BASE_SCREEN);
    world.intput_block_frame = 1;
    world.clear_combat_input_latches();

    while (registry.players.entities.size() > 0) {
        registry.remove_all_components_of(registry.players.entities.back());
    }
    while (registry.platforms.entities.size() > 0) {
        registry.remove_all_components_of(registry.platforms.entities.back());
    }
    while (registry.enemies.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemies.entities.back());
    }
    while (registry.enemy_spawners.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemy_spawners.entities.back());
    }
    if (registry.pollutionStates.has(world.pollution_entity)) {
        registry.remove_all_components_of(world.pollution_entity);
    }
    while (registry.bossFathers.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossFathers.entities.back());
    }
    while (registry.bossChildCores.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossChildCores.entities.back());
    }
    while (registry.bossTurrets.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossTurrets.entities.back());
    }
    while (registry.bossFightStates.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossFightStates.entities.back());
    }
    while (registry.bossAnimationStates.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossAnimationStates.entities.back());
    }
    while (registry.bossHealthBars.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossHealthBars.entities.back());
    }
    while (registry.bossUIElements.entities.size() > 0) {
        registry.remove_all_components_of(registry.bossUIElements.entities.back());
    }
    while (registry.projectiles.entities.size() > 0) {
        registry.remove_all_components_of(registry.projectiles.entities.back());
    }
    while (registry.enemyBullets.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemyBullets.entities.back());
    }
    while (registry.itemComponents.entities.size() > 0) {
        registry.remove_all_components_of(registry.itemComponents.entities.back());
    }
    while (registry.destructibles.entities.size() > 0) {
        registry.remove_all_components_of(registry.destructibles.entities.back());
    }
    while (registry.tutorialTriggers.entities.size() > 0) {
        registry.remove_all_components_of(registry.tutorialTriggers.entities.back());
    }
    clear(world);

    world.evacuation_system.clearAll();
    world.platform_entities.clear();
    while (registry.enemyPaths.entities.size() > 0) {
        registry.remove_all_components_of(registry.enemyPaths.entities.back());
    }
    world.path_planning_system.clear_path_debug(world.enemy_path_debug_entities);
    world.path_planning_system.clear_vision_debug(world.enemy_vision_debug_entities);

    world.clearBackgrounds();

    world.load_level_from_file("data/levels/base.txt");
    world.background_entity = world.createBackground();
    world.base_system.close_context();
    world.base_system.clear_selection();
    sync_player_inventory(world);

    for (Entity plat : registry.platforms.entities) {
        if (!registry.motions.has(plat)) continue;
        Motion& m = registry.motions.get(plat);
        m.scale = vec2(PLATFORM_TILE_SIZE, PLATFORM_TILE_SIZE);
    }

    CharacterType ctype = CharacterType::Prototype;
    if (registry.characterIdentities.has(world.player_entity))
        ctype = registry.characterIdentities.get(world.player_entity).type;

    auto& anim = registry.spriteAnimations.emplace(world.player_entity);
    anim.frame_count = 7;
    anim.base_fps = 6.f;
    anim.max_fps = 14.f;
    anim.speed_for_max_fps = 200.f;

    anim.first_texture = get_character_texture(ctype, CharacterAnimState::Running, 0);
    registry.renderRequests.get(world.player_entity).used_texture = get_character_texture(ctype, CharacterAnimState::Standing, 0);
    space_was_down = false;

    std::cout << "Base initialized!" << std::endl;
}

bool BaseWorldSystem::step(WorldSystem& world, float elapsed_ms) {
    if (renderer != nullptr && elapsed_ms > 0.f) {
        float instant_fps = 1000.f / elapsed_ms;
        if (world.smoothed_fps <= 0.f) {
            world.smoothed_fps = instant_fps;
        } else {
            world.smoothed_fps = world.smoothed_fps * 0.9f + instant_fps * 0.1f;
        }
        renderer->set_fps_value(world.smoothed_fps);
    }

    elapsed_ms = std::min(elapsed_ms, 60.f);
    float dt = elapsed_ms / 1000.f;

    if (!registry.players.has(world.player_entity) || !registry.motions.has(world.player_entity) ||
        !registry.inputs.has(world.player_entity) || !registry.renderRequests.has(world.player_entity)) {
        return true;
    }

    Player& player = registry.players.get(world.player_entity);
    Motion& motion = registry.motions.get(world.player_entity);
    Input& input = registry.inputs.get(world.player_entity);

    auto update_interactable_range = [&](Entity entity) {
        if (!registry.renderRequests.has(entity) ||
            !registry.interactable.has(entity) ||
            !registry.motions.has(entity)) {
            return false;
        }

        Interactable& interactable = registry.interactable.get(entity);
        Motion& interactable_motion = registry.motions.get(entity);
        interactable.in_range = glm::distance(motion.position, interactable_motion.position) < interactable.range;
        return interactable.in_range;
    };

    bool stash_in_range = update_interactable_range(stash_entity);
    bool shop_in_range = update_interactable_range(shop_entity);
    BasePortal* active_portal = nullptr;
    const bool boss_unlocked = world.base_system.stage1_clear && world.base_system.stage2_clear;
    for (BasePortal& portal : portals) 
    {
        if (registry.interactable.has(portal.entity))
        {
            Interactable& interactable = registry.interactable.get(portal.entity);
            if (portal.target_level_path == "data/levels/boss.txt")
            {
                if (boss_unlocked)
                {
                    interactable.prompt_text = "Press F to Enter Boss Fight";
                }
                else
                {
                    interactable.prompt_text = "You can not enter before pass all stage";
                }
            }
        }

        if (update_interactable_range(portal.entity) && active_portal == nullptr) 
        {
            active_portal = &portal;
        }
    }
    const bool ui_blocking_open = is_overlay_ui_open() || world.backpack_system.is_open();

    if (ui_blocking_open) {
        if (registry.interactable.has(stash_entity)) {
            registry.interactable.get(stash_entity).in_range = false;
        }
        if (registry.interactable.has(shop_entity)) {
            registry.interactable.get(shop_entity).in_range = false;
        }
        for (const BasePortal& portal : portals) {
            if (registry.interactable.has(portal.entity)) {
                registry.interactable.get(portal.entity).in_range = false;
            }
        }
        stash_in_range = false;
        shop_in_range = false;
        active_portal = nullptr;
    }

    const bool left_down = !ui_blocking_open &&
        world.window != nullptr &&
        glfwGetKey(world.window, GLFW_KEY_A) == GLFW_PRESS;
    const bool right_down = !ui_blocking_open &&
        world.window != nullptr &&
        glfwGetKey(world.window, GLFW_KEY_D) == GLFW_PRESS;
    const bool space_down = !ui_blocking_open &&
        world.window != nullptr &&
        glfwGetKey(world.window, GLFW_KEY_SPACE) == GLFW_PRESS;

    input.left_pressed = left_down;
    input.right_pressed = right_down;

    float target_direction = 0.f;
    if (left_down) target_direction -= 1.f;
    if (right_down) target_direction += 1.f;

    if (ui_blocking_open) {
        input.left_pressed = false;
        input.right_pressed = false;
        input.space_pressed = false;
        target_direction = 0.f;
        motion.velocity.x = 0.f;
    }

    if (target_direction != 0.f) {
        float target_velocity = target_direction * motion.move_speed;
        float acceleration_step = motion.acceleration * dt;

        if (motion.velocity.x < target_velocity) {
            motion.velocity.x = std::min(motion.velocity.x + acceleration_step, target_velocity);
        } else if (motion.velocity.x > target_velocity) {
            motion.velocity.x = std::max(motion.velocity.x - acceleration_step, target_velocity);
        }
    } else {
        float deceleration_step = motion.deceleration * dt;

        if (motion.velocity.x > 0.f) {
            motion.velocity.x = std::max(motion.velocity.x - deceleration_step, 0.f);
        } else if (motion.velocity.x < 0.f) {
            motion.velocity.x = std::min(motion.velocity.x + deceleration_step, 0.f);
        }
    }

    const bool jump_pressed_this_frame = space_down && !space_was_down;
    if (jump_pressed_this_frame) {
        bool falling_or_still = (motion.velocity.y >= -10.f);
        if (player.is_grounded && falling_or_still) {
            motion.velocity.y = -motion.jump_force;
            player.is_grounded = false;
        }
    }

    world.physics_system.step(elapsed_ms);
    world.clamp_to_screen();

    if (!ui_blocking_open && stash_in_range && input.key_F_pressed) {
        input.key_F_pressed = false;
        character_ui_open = false;
        loadout_ui_open = true;
        shop_ui_open = false;
        world.base_system.current_tab = BaseTab::Loadout;
        world.base_system.close_context();
        world.base_system.clear_selection();
        sync_player_inventory(world);
        world.refresh_base_ui();
    } else if (!ui_blocking_open && shop_in_range && input.key_F_pressed) {
        input.key_F_pressed = false;
        character_ui_open = false;
        loadout_ui_open = false;
        shop_ui_open = true;
        world.base_system.current_tab = BaseTab::Shop;
        world.base_system.close_context();
        world.base_system.clear_selection();
        world.refresh_base_ui();
    } else if (!ui_blocking_open && active_portal != nullptr && input.key_F_pressed) {
        input.key_F_pressed = false;

        if (active_portal->target_level_path == "data/levels/boss.txt" && !boss_unlocked) 
        {
            return true;
        }

        world.next_level_path = active_portal->target_level_path;
        character_ui_open = true;
        loadout_ui_open = false;
        shop_ui_open = false;
        world.base_system.current_tab = BaseTab::Character;
        world.base_system.close_context();
        world.base_system.clear_selection();
        world.refresh_base_ui();
    }

    float cam_x = motion.position.x - WINDOW_WIDTH_PX * 0.5f;
    float cam_y = motion.position.y - WINDOW_HEIGHT_PX * 0.5f;
    cam_x = std::clamp(cam_x, 0.f, std::max(0.f, world.LEVEL_WIDTH_PX - (float)WINDOW_WIDTH_PX));
    cam_y = std::clamp(cam_y, 0.f, std::max(0.f, world.LEVEL_HEIGHT_PX - (float)WINDOW_HEIGHT_PX));
    vec2 cam_target = {cam_x, cam_y};
    if (!world.camera_initialized) {
        world.camera_pos = cam_target;
        world.camera_initialized = true;
    } else {
        float alpha = std::clamp(dt * 5.f, 0.f, 1.f);
        world.camera_pos = world.camera_pos + (cam_target - world.camera_pos) * alpha;
    }
    renderer->set_camera(world.camera_pos);
    world.updateBackgrounds();

    CharacterType ctype = registry.characterIdentities.get(world.player_entity).type;

    RenderRequest& rr = registry.renderRequests.get(world.player_entity);
    const vec2 standing_scale = get_player_scale_from_texture(get_character_texture(ctype, CharacterAnimState::Standing, 0));
    const vec2 run_scale = get_player_scale_from_texture(get_character_texture(ctype, CharacterAnimState::Running, 0));
    const vec2 jump_scale = get_player_scale_from_texture(get_character_texture(ctype, CharacterAnimState::Jump, 0));
    float facing = (motion.scale.x >= 0.f) ? 1.f : -1.f;
    if (target_direction != 0.f) {
        facing = (target_direction > 0.f) ? 1.f : -1.f;
    }

    if (!player.is_grounded) {
        rr.used_texture = get_character_texture(ctype, CharacterAnimState::Jump, 0);
        motion.scale = jump_scale;
        motion.scale.x = std::abs(jump_scale.x) * facing;
    } else if (std::abs(motion.velocity.x) > 5.f) {
        SpriteAnimation& anim = registry.spriteAnimations.get(world.player_entity);
        if (ctype == CharacterType::Yingxuan) {
            constexpr float yingxuan_run_transition_ms = 120.f;
            constexpr float yingxuan_run_loop_slowdown = 3.5f;

            if (!anim.running_last_frame) {
                anim.running_last_frame = true;
                anim.running_transition_exit = false;
                anim.running_transition_ms = yingxuan_run_transition_ms;
                anim.playing = false;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }

            if (anim.running_transition_ms > 0.f) {
                anim.running_transition_ms = std::max(0.f, anim.running_transition_ms - elapsed_ms);
                rr.used_texture = get_character_texture(ctype, CharacterAnimState::Running, 0);
            } else {
                const TEXTURE_ASSET_ID loop_first = get_character_texture(ctype, CharacterAnimState::Running, 1);
                if (anim.first_texture != loop_first || anim.frame_count != 2) {
                    anim.first_texture = loop_first;
                    anim.frame_count = 2;
                    anim.frame = 0;
                    anim.timer_ms = 0.f;
                }

                anim.playing = true;
                float t = std::clamp(std::abs(motion.velocity.x) / anim.speed_for_max_fps, 0.f, 1.f);
                float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
                float frame_ms = (1000.f / fps) * yingxuan_run_loop_slowdown;
                anim.timer_ms += elapsed_ms;
                while (anim.timer_ms >= frame_ms) {
                    anim.timer_ms -= frame_ms;
                    anim.frame = (anim.frame + 1) % anim.frame_count;
                }

                rr.used_texture = (TEXTURE_ASSET_ID)((int)anim.first_texture + anim.frame);
            }
        } else {
            if (anim.first_texture != get_character_texture(ctype, CharacterAnimState::Running, 0) || anim.frame_count != 7) {
                anim.first_texture = get_character_texture(ctype, CharacterAnimState::Running, 0);
                anim.frame_count = 7;
                anim.frame = 0;
                anim.timer_ms = 0.f;
            }

            float t = std::clamp(std::abs(motion.velocity.x) / anim.speed_for_max_fps, 0.f, 1.f);
            float fps = anim.base_fps + t * (anim.max_fps - anim.base_fps);
            float frame_ms = 1000.f / fps;
            anim.timer_ms += elapsed_ms;
            while (anim.timer_ms >= frame_ms) {
                anim.timer_ms -= frame_ms;
                anim.frame = (anim.frame + 1) % anim.frame_count;
            }

            rr.used_texture = (TEXTURE_ASSET_ID)((int)anim.first_texture + anim.frame);
        }

        motion.scale = run_scale;
        motion.scale.x = std::abs(run_scale.x) * facing;
    } else {
        SpriteAnimation& anim = registry.spriteAnimations.get(world.player_entity);
        if (ctype == CharacterType::Yingxuan && anim.running_last_frame) {
            anim.running_last_frame = false;
            anim.running_transition_exit = true;
            anim.running_transition_ms = 120.f;
            anim.frame = 0;
            anim.timer_ms = 0.f;
        }

        if (ctype == CharacterType::Yingxuan && anim.running_transition_exit && anim.running_transition_ms > 0.f) {
            anim.playing = false;
            anim.running_transition_ms = std::max(0.f, anim.running_transition_ms - elapsed_ms);
            rr.used_texture = get_character_texture(ctype, CharacterAnimState::Running, 3);
            motion.scale = run_scale;
            motion.scale.x = std::abs(run_scale.x) * facing;
        } else {
            if (ctype == CharacterType::Yingxuan) {
                anim.running_transition_exit = false;
                anim.running_transition_ms = 0.f;
            }
            rr.used_texture = get_character_texture(ctype, CharacterAnimState::Standing, 0);
            motion.scale = standing_scale;
            motion.scale.x = std::abs(standing_scale.x) * facing;
        }
    }

    input.space_pressed = false;
    input.key_F_pressed = false;
    input.left_clicked = false;
    input.right_clicked = false;
    space_was_down = space_down;
    return true;
}

void BaseWorldSystem::on_key(WorldSystem& world, int key, int action) {
    if (!registry.inputs.has(world.player_entity)) return;
    Input& input = registry.inputs.get(world.player_entity);

    if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
        if (!is_overlay_ui_open()) {
            const bool was_open = world.backpack_system.is_open();
            world.backpack_system.toggle(world.player_entity, GAME_SCREEN_ID::BASE_SCREEN);
            if (was_open && !world.backpack_system.is_open()) {
                sync_run_backpack_from_player(world);
            }
            world.intput_block_frame = 1;
            world.clear_combat_input_latches();
        }
        return;
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (world.ui_system != nullptr && world.ui_system->handle_base_inspect_escape()) {
            return;
        }
        if (world.backpack_system.is_open()) {
            if (!world.backpack_system.handle_escape()) {
                world.backpack_system.close(GAME_SCREEN_ID::BASE_SCREEN);
                sync_run_backpack_from_player(world);
            }
        } else if (is_overlay_ui_open()) {
            close_overlay_ui(world);
        } else {
            world.set_game_screen(GAME_SCREEN_ID::START_SCREEN);
        }
        return;
    }

    if (is_overlay_ui_open() || world.backpack_system.is_open()) {
        if (key == GLFW_KEY_F && action == GLFW_PRESS) input.key_F_pressed = false;
        return;
    }

    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        if (world.audio_system) 
        {
            world.audio_system->play_sound("interact");
        }
        input.key_F_pressed = true;
    }
}
