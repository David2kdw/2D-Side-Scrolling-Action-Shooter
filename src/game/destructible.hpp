#pragma once

#include "engine/common/common.hpp"
#include "game/components.hpp"
#include "engine/audio/audio_system.hpp"

struct DestructibleConfig {
    DestructibleType type = DestructibleType::WoodBox;
    float max_hp = 20.f;
    vec2 scale = {45.f, 45.f};
    vec2 hitbox = {45.f, 45.f};
    TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::ITEM_WOODBOX;
};

const DestructibleConfig& get_destructible_config(DestructibleType type);
Entity create_destructible(vec2 position, DestructibleType type);
bool destructible_apply_damage(Entity d, float damage, AudioSystem* audio_system = nullptr);
