#pragma once

#include "engine/common/common.hpp"
#include "engine/render/render_types.hpp"
#include "game/registry.hpp"

class CrosshairSystem {
public:
    void init(GLFWwindow* window, vec2 size_px, TEXTURE_ASSET_ID texture);

    void update(vec2 mouse_screen, vec2 camera_top_left);

    void clear();

    Entity entity() const { return crosshair_entity; }

    void set_texture(TEXTURE_ASSET_ID tex);

private:
    GLFWwindow* window = nullptr;
    Entity crosshair_entity;
    vec2 size_px;
    TEXTURE_ASSET_ID texture;
};