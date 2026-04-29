#include "game/crosshair_system.hpp"

void CrosshairSystem::init(GLFWwindow* win, vec2 size, TEXTURE_ASSET_ID tex)
{
    clear();
    window = win;
    size_px = size;
    texture = tex;

    if (window)
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    crosshair_entity = Entity();

    // Motion (position will be updated each frame)
    Motion& motion = registry.motions.emplace(crosshair_entity);
    motion.position = {0.f, 0.f};
    motion.velocity = {0.f, 0.f};
    motion.scale = size_px;
    motion.angle = 0.f;

    // RenderRequest: textured sprite
    RenderRequest& rr = registry.renderRequests.emplace(crosshair_entity);
    rr.used_effect = EFFECT_ASSET_ID::TEXTURED;
    rr.used_geometry = GEOMETRY_BUFFER_ID::SPRITE;
    rr.used_texture = texture;

    registry.uiTags.emplace(crosshair_entity);
}

void CrosshairSystem::clear()
{
    if (registry.motions.has(crosshair_entity) ||
        registry.renderRequests.has(crosshair_entity) ||
        registry.uiTags.has(crosshair_entity)) {
        registry.remove_all_components_of(crosshair_entity);
    }
}

void CrosshairSystem::update(vec2 mouse_screen, vec2 camera_top_left)
{
    if (!registry.motions.has(crosshair_entity))
        return;

    Motion& motion = registry.motions.get(crosshair_entity);

    // Convert from screen-space to world-space, so it sticks to the screen even with camera movement
    motion.position = camera_top_left + mouse_screen;

    // Keep size stable
    motion.scale = size_px;

    // No physics for crosshair
    motion.velocity = {0.f, 0.f};
    motion.angle = 0.f;
}

void CrosshairSystem::set_texture(TEXTURE_ASSET_ID tex)
{
    texture = tex;
    if (registry.renderRequests.has(crosshair_entity))
    {
        registry.renderRequests.get(crosshair_entity).used_texture = tex;
    }
       
}