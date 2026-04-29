#pragma once

#include "engine/common/common.hpp"

enum class GAME_SCREEN_ID;
enum class CharacterType;
enum class TEXTURE_ASSET_ID;
class RenderSystem;

class HUDSystem {
public:
    static void set_enabled(bool enabled);
    static bool is_enabled();

    void draw(RenderSystem& renderer, GAME_SCREEN_ID current_screen) const;

private:
    void draw_player_hud(RenderSystem& renderer, Entity player) const;
    void draw_skill_hud(RenderSystem& renderer, Entity player) const;
    void draw_auxiliary_left_hud(RenderSystem& renderer, Entity player, float start_y) const;
    void draw_pollution(RenderSystem& renderer) const;
    TEXTURE_ASSET_ID get_portrait_texture(CharacterType type) const;
};
