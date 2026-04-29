#pragma once

#include "game/components.hpp"
#include "game/item.hpp"
#include "game/save_system.hpp"
#include <vector>
#include "game/trading_system.hpp"

class UISystem;
struct BaseScreenState;

class BaseSystem {
public:
    static constexpr int selectable_character_count = 2;

    BaseSystem() = default;
    ~BaseSystem() = default;

    BaseTab current_tab = BaseTab::Character;
    int char_page = 0;
    int char_page_max = selectable_character_count;
    CharacterType selected_character = CharacterType::Fence;

    Inventory stash;
    Inventory run_backpack;
    SkillItemInventory loadout_skill_items{};
    int loadout_capacity = 300;

    Entity hall_merchant = Entity::invalid();


    int  ctx_slot = -1;
    bool ctx_open = false;
    bool ctx_is_stash = true;
    bool ctx_is_shop = false;
    bool ctx_is_skill_slot = false;
    int  selected_slot = -1;
    bool selected_is_stash = true;

    void init_new_game();

    void init_from_load();

    void return_from_playing(Entity player);

    void deploy_to_player(Entity player);

    bool transfer_one(bool stash_to_bp, int item_index);

    bool transfer_all(bool stash_to_bp, int item_index);

    bool can_add_to_backpack(int qty) const;
    bool has_loadout_items() const;

    int backpack_used() const;
    ItemId get_visible_item_id(bool is_stash, int slot) const;
    ItemId get_shop_item_id(int shop_slot) const;

    bool open_context(int slot, bool is_stash, vec2 mouse_pos);
    bool open_skill_slot_context(int slot);
    bool open_hover_context(int slot, bool is_stash);
    bool open_hover_skill_slot_context(int slot);
    void close_context();
    void toggle_selection(int slot, bool is_stash);
    void clear_selection();
    void set_selected_character(CharacterType type);
    void set_character_page(int page);
    void cycle_character_page(int delta);
    CharacterType character_for_page(int page) const;
    int page_for_character(CharacterType type) const;

    bool save_stash(SaveSystem& save_sys, int slot_id);
    bool save_stash_only(SaveSystem& save_sys, int slot_id);
    bool load_stash(SaveSystem& save_sys, int slot_id);

    void set_hall_merchant(Entity entity) { hall_merchant = entity; };
    void set_trading_system(trading_system* ts) { trading_system = ts; };

    bool buy_one(int shop_slot);
    bool buy_ten(int shop_slot);
    bool buy_all(int shop_slot);
    bool sell_one(int stash_slot);
    bool sell_ten(int stash_slot);
    bool sell_all(int stash_slot);
    bool equip_loadout_skill_item(int item_slot, bool from_stash, int skill_slot = -1);
    bool unequip_loadout_skill_item(int skill_slot);

    BaseScreenState build_state() const;

    bool stage1_clear  = false;
    bool stage2_clear  = false;
    void mark_stage_cleared(const std::string& level_path);

private:
    bool buy_quantity(int shop_slot, int quantity);
    bool sell_quantity(int stash_slot, int quantity);
    trading_system* trading_system = nullptr;
};
