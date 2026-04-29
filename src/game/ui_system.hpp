#pragma once

#include "engine/common/common.hpp"
#include "game/components.hpp"
#include "game/item.hpp"
#include "game/item_insepct_system.hpp"

class RenderSystem;

enum class BaseScreenMode {
    Hidden = 0,
    LegacyFullBase,
    WorldCharacterOverlay,
    WorldLoadoutOverlay,
    WorldShopOverlay,
};

struct BaseScreenState {
    BaseScreenMode mode = BaseScreenMode::LegacyFullBase;
    BaseTab tab = BaseTab::Character;
    int char_page = 0;
    int char_page_max = 2;
    CharacterType selected_character = CharacterType::Fence;
    bool deploy_enabled = true;

    //loadout
    Inventory* stash = nullptr;
    Inventory* run_backpack = nullptr;
    SkillItemInventory* loadout_skill_items = nullptr;
    int loadout_capacity = 300;

    //moue
    int ctx_slot = -1;
    bool ctx_open = false;
    bool ctx_is_stash = true;
    bool ctx_is_skill_slot = false;
    int selected_slot = -1;
    bool selected_is_stash = true;

    Entity hall_merchant = Entity::invalid();
};

struct BaseHoverTarget {
    bool over_slot = false;
    bool over_menu = false;
    int slot = -1;
    bool is_stash = true;
    bool is_skill_slot = false;
};


class UISystem {

public:

    UISystem() = default;
    
    ~UISystem() = default;

    void init(RenderSystem* renderer);

    void step(float elapsed_ms, GAME_SCREEN_ID current_screen);

    void on_mouse_move(vec2 mouse_pos, GAME_SCREEN_ID current_screen);


    bool on_mouse_button(int button, int action, vec2 mouse_pos, 
        GAME_SCREEN_ID current_screen, int& out_clicked_button,
        bool& out_is_right_click);

    void switch_screen_ui(GAME_SCREEN_ID old_screen, GAME_SCREEN_ID new_screen);

    //load screen
    void create_load_screen(LoadScreenMode mode);

    void show_overwrite_confirm(int slot_id);

    void hide_overwrite_confirm();
    void show_confirm_dialog(GAME_SCREEN_ID screen,
                         const std::string& message,
                         int yes_button_id,
                         int no_button_id);
    void hide_confirm_dialog();
    bool is_confirm_dialog_visible() const { return confirm_visible; }

    //base screen
    void create_base_screen(BaseTab tab);
    void clear_base_screen();
    
    void create_stage_clear_screen(StageClear stageClearData);
    void clear_stage_clear_screen();

    
    void set_base_state(const BaseScreenState& state) { base_state = state; }
    BaseScreenMode get_base_mode() const { return base_state.mode; }
    BaseHoverTarget hit_test_base_hover(vec2 mouse_pos) const;
    void show_base_center_message(const std::string& text, float duration_ms);
    void clear_base_center_message();
    bool is_base_inspect_open() const { return base_inspect_overlay.is_open(); }
    void open_base_inspect(ItemId id);
    void close_base_inspect();
    bool handle_base_inspect_mouse(int button, int action, vec2 mouse_pos);
    bool handle_base_inspect_escape();

private:

    RenderSystem* renderer = nullptr;
    BaseScreenState base_state;

    void create_start_screen();

    void destroy_screen_entities(GAME_SCREEN_ID screen);

    // load screen highlights
    Entity slot_highlights[3];
    bool slot_has_data[3] = {false, false, false};
    float ls_card_x = 0.f, ls_card_w = 0.f, ls_card_h = 0.f;
    float ls_card_start_y = 0.f, ls_card_spacing = 0.f;
    bool overwrite_showing = false;
    ItemInsepctSystem base_inspect_overlay;
    Entity base_center_message_entity = Entity();
    std::string base_center_message;
    float base_center_message_timer_ms = 0.f;

    void build_base_common(float w, float h);
    void build_character_tab(float w, float h);
    void build_shop_tab(float w, float h);
    void build_loadout_tab(float w, float h);
    void rebuild_base_center_message();

    bool confirm_visible = false;
    GAME_SCREEN_ID confirm_screen = GAME_SCREEN_ID::START_SCREEN;
    std::vector<Entity> confirm_dialog_entities;
    std::vector<Entity> confirm_hidden_entities;
};
