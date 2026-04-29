#pragma once

#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"
#include "game/crosshair_system.hpp"
#include "engine/common/player.hpp"

class AimSystem 
{
public:
    struct Config 
    {
        float aim_speed_multiplier = 0.4f;
        float dead_zone_px = 4.f;

        TEXTURE_ASSET_ID crosshair_green = TEXTURE_ASSET_ID::CROSSHAIR_GREEN;
        TEXTURE_ASSET_ID crosshair_red   = TEXTURE_ASSET_ID::CROSSHAIR_RED;
    };

    void init(CrosshairSystem* crosshair);
    void init(CrosshairSystem* crosshair, Config cfg);
    bool is_aiming() const { return aiming; }

    void update(Entity player_entity, float cam_x, float cam_y);

    float speed_multiplier() const { return aiming ? cfg.aim_speed_multiplier : 1.f; }

private:
    CrosshairSystem* crosshair = nullptr;
    Config cfg{};
    bool aiming = false;

    float compute_mouse_facing(const Motion& motion, const Input& input, float cam_x, float cam_y) const;
};
