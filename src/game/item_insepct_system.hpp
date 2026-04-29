#pragma once

#include <vector>

#include "engine/common/common.hpp"
#include "game/components.hpp"
#include "game/item.hpp"

class ItemInsepctSystem {
    
public:

    ItemInsepctSystem() = default;

    void open(ItemId id, GAME_SCREEN_ID screen,
        int hide_text_min_z, int hide_text_max_z,
        int z_base = 21, float title_left_offset = 0.f);

    void close();

    bool is_open() const { return is_open_; }

    bool contains(vec2 mouse) const;
    bool contains_back_button(vec2 mouse) const;
    void on_mouse_move(vec2 mouse);

    void set_screen(GAME_SCREEN_ID screen);

    bool has_created_ui() const { return ui_created_; }

    bool is_ui_alive() const;

    void invalidate();

private:
    struct HiddenTextState {
        Entity entity = Entity::invalid();
        bool was_visible = false;
    };

    void ensure_created(GAME_SCREEN_ID screen);
    void create_ui(GAME_SCREEN_ID screen);
    void set_layer_base(int z_base);
    void hide_underlay_text(GAME_SCREEN_ID screen, int min_z, int max_z);
    void restore_underlay_text();

    bool ui_created_ = false;
    bool is_open_ = false;
    GAME_SCREEN_ID screen_ = GAME_SCREEN_ID::START_SCREEN;
    ItemId current_item_ = ItemId::ITEM_COUNT;

    Entity overlay_ = Entity::invalid();
    Entity panel_ = Entity::invalid();
    Entity icon_ = Entity::invalid();
    Entity name_ = Entity::invalid();
    Entity subtitle_ = Entity::invalid();
    Entity back_bg_ = Entity::invalid();
    Entity back_text_ = Entity::invalid();

    std::vector<HiddenTextState> hidden_text_states_;
};
