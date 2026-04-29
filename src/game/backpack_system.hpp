#pragma once

#include "engine/common/common.hpp"
#include "game/components.hpp"
#include "game/item_insepct_system.hpp"
#include <vector>
#include <string>
#include "engine/common/player.hpp"
#include "game/components.hpp"

struct GLFWwindow;

enum class DropAction
{
    None,
    Drop1,
    DropAll
};

enum class BackpackContextAction
{
    None = -1,
    Use = 0,
    Inspect,
    DropOne,
    DropAll
};

class BackpackSystem
{

public:
    BackpackSystem() = default;

    ~BackpackSystem() = default;

    void init(GLFWwindow *window);

    void open(Entity player, GAME_SCREEN_ID screen = GAME_SCREEN_ID::PLAYING_SCREEN);
    void close(GAME_SCREEN_ID screen = GAME_SCREEN_ID::PLAYING_SCREEN);
    void toggle(Entity player, GAME_SCREEN_ID screen = GAME_SCREEN_ID::PLAYING_SCREEN);

    bool is_open() const;
    bool handle_escape();
    bool consume_return_to_base_request();

    void step(float elapsed_ms, Entity player);

    bool on_mouse_move(vec2 mouse);
    bool on_mouse_button(int button, int action, vec2 mouse);

private:
    GLFWwindow *window = nullptr;
    bool is_opened = false;
    GAME_SCREEN_ID current_screen = GAME_SCREEN_ID::PLAYING_SCREEN;

    Entity cached_player;
    bool has_cached_player = false;

    bool ui_created = false;
    std::vector<Entity> backpack_entities;
    Entity capacity_label_entity;

    static const int GRID_COLS = 5;
    static const int GRID_ROWS = 4;
    static const int MAX_SLOTS = GRID_COLS * GRID_ROWS;
    float grid_left = 0, grid_top = 0, cell_size = 0, cell_pad = 0;

    struct ItemSlot
    {
        Entity cell_bg;
        Entity icon;
        Entity qty_text;
    };
    ItemSlot item_slots[MAX_SLOTS];

    static constexpr int PASSIVE_SLOT_COUNT = SkillItemInventory::MAX_SKILL_ITEMS;
    struct PassiveSkillSlotUi
    {
        Entity frame;
        Entity cell_bg;
        Entity icon;
    };
    PassiveSkillSlotUi passive_skill_slots[PASSIVE_SLOT_COUNT];

    int slot_to_item_index[MAX_SLOTS];

    Entity highlight_entity;
    Entity selection_entity;
    int hovered_slot = -1;
    int selected_slot = -1;

    bool context_menu_open = false;
    int context_slot = -1;
    Entity context_bg;
    Entity context_use;
    Entity context_inspect;
    Entity context_drop_one;
    Entity context_drop_all;
    Entity context_fill_one;
    Entity context_fill_all;
    BackpackContextAction context_hovered = BackpackContextAction::None;
    float context_menu_x = 0, context_menu_y = 0;
    float context_btn_w = 150.f, context_btn_h = 32.f;

    bool hold_active = false;
    DropAction hold_action = DropAction::None;
    float hold_elapsed_ms = 0.f;
    float hold_required_ms = 500.f;

    Entity feedback_text;
    float feedback_timer_ms = 0.f;
    bool pending_return_to_base = false;

    void creat_backpack_ui();
    bool is_ui_alive() const;
    void invalidate_ui_cache();
    void set_visible(bool visible);

    void set_screen(GAME_SCREEN_ID screen);
    void sync_data();
    void reset_interaction();
    void show_feedback(const std::string& text,
        vec3 color = vec3(0.3f, 1.f, 0.3f),
        float duration_ms = 1000.f);

    void open_context_menu(int slot, vec2 pos);
    void close_context_menu();
    void start_hold(DropAction action);
    void cancel_hold();
    void execute_use();
    void execute_drop();
    void open_inspect_modal(ItemId id);
    void close_inspect_modal();
    bool is_inside_inspect_panel(vec2 mouse) const;
    bool is_inside_context_menu(vec2 mouse) const;
    int selectable_grid_slot_at(vec2 mouse);
    int selectable_passive_skill_slot_at(vec2 mouse) const;
    BackpackContextAction selectable_context_action_at(vec2 mouse);

    ItemInsepctSystem inspect_overlay_ui;
};
