#include "base_system.hpp"
#include "game/ui_system.hpp"
#include "game/registry.hpp"
#include <iostream>
#include <algorithm>


static std::vector<ItemId> build_shop_shelf(const CanTrade& trade) {
    std::vector<ItemId> shelf;

    if (trade.use_stock) {
        for (const auto& [id, qty] : trade.stock) {
            if (is_valid_item_id(id) && qty > 0) shelf.push_back(id);
        }
        if (shelf.empty()) {
            for (const auto& [id, price] : trade.buy_price) {
                (void)price;
                if (is_valid_item_id(id)) shelf.push_back(id);
            }
        }
    } else {
        for (const auto& [id, price] : trade.buy_price) {
            (void)price;
            if (is_valid_item_id(id)) shelf.push_back(id);
        }
    }

    std::sort(shelf.begin(), shelf.end(), [](ItemId a, ItemId b) {
        return (int)a < (int)b;
    });
    shelf.erase(std::unique(shelf.begin(), shelf.end()), shelf.end());
    return shelf;
}

namespace {
int resolve_visible_item_index(const Inventory& inv, int visible_index)
{
    if (visible_index < 0) return -1;
    int current_visible = 0;
    for (int i = 0; i < (int)inv.items.size(); ++i) {
        const Item& item = inv.items[i];
        if (!is_valid_item_id(item.id) || item.quantity <= 0) continue;
        if (current_visible == visible_index) return i;
        ++current_visible;
    }

    return -1;
}

    Entity ensure_trade_proxy_player()
    {
    static Entity proxy = Entity();
    if (!registry.inventory.has(proxy)) {
        registry.inventory.emplace(proxy);
    }
    return proxy;
    }

    ItemId shop_slot_to_item(Entity merchant, int shop_slot)
{
    if (!registry.canTrade.has(merchant)) return ItemId::ITEM_COUNT;
    const CanTrade& trade = registry.canTrade.get(merchant);

    std::vector<ItemId> shelf = build_shop_shelf(trade);
    if (shop_slot < 0 || shop_slot >= (int)shelf.size()) return ItemId::ITEM_COUNT;
    return shelf[shop_slot];
}

CharacterType sanitize_selectable_character(CharacterType type)
{
    switch (type) {
    case CharacterType::Fence:
    case CharacterType::Yingxuan:
        return type;
    default:
        return CharacterType::Fence;
    }
}

CharacterType selectable_character_by_page(int page)
{
    static const CharacterType selectable_characters[BaseSystem::selectable_character_count] = {
        CharacterType::Fence,
        CharacterType::Yingxuan,
    };

    page = std::clamp(page, 0, BaseSystem::selectable_character_count - 1);
    return selectable_characters[page];
}

int selectable_page_by_character(CharacterType type)
{
    type = sanitize_selectable_character(type);
    return (type == CharacterType::Yingxuan) ? 1 : 0;
}

}


void BaseSystem::init_new_game() {
    current_tab = BaseTab::Character;
    char_page_max = selectable_character_count;
    selected_character = CharacterType::Fence;
    set_character_page(0);

    stash.items.clear();
    stash.capacity = 300;
    add_item(stash, ItemId::Ammo, 120);
    add_item(stash, ItemId::Gold, 200);

    add_item(stash, ItemId::ReadableDocument_Fence_Weapon_1, 1);
    add_item(stash, ItemId::ReadableDocument_Fence_Weapon_2, 1);
    add_item(stash, ItemId::ReadableDocument_Fence_Weapon_3, 1);
    add_item(stash, ItemId::ReadableDocument_Fence_File, 1);
    add_item(stash, ItemId::ReadableDocument_Liangyi_File, 1);
    add_item(stash, ItemId::ReadableDocument_File_Background, 1);
    add_item(stash, ItemId::ReadableDocument_File_ACIA_Summary, 1);
    add_item(stash, ItemId::ReadableDocument_File_Red_Moon_infection, 1);
    add_item(stash, ItemId::ReadableDocument_File_Boss, 1);

    run_backpack.items.clear();
    run_backpack.capacity = loadout_capacity;
    loadout_skill_items = SkillItemInventory{};
    stage1_clear  = false;
    stage2_clear  = false;

    clear_selection();
    close_context();

}

void BaseSystem::init_from_load() {

    current_tab = BaseTab::Character;
    char_page_max = selectable_character_count;
    selected_character = CharacterType::Fence;
    set_character_page(0);

    run_backpack.items.clear();
    run_backpack.capacity = loadout_capacity;
    loadout_skill_items = SkillItemInventory{};

    clear_selection();
    close_context();
}

void BaseSystem::return_from_playing(Entity player) {
    if (registry.inventory.has(player)) {
        Inventory& inv = registry.inventory.get(player);
        for (auto& item : inv.items) {
            if (is_valid_item_id(item.id) && item.quantity > 0) {
                add_item(stash, item.id, item.quantity);
            }
        }
        inv.items.clear();
    }

    run_backpack.items.clear();

    clear_selection();
    close_context();
    current_tab = BaseTab::Character;
    char_page_max = selectable_character_count;
    set_character_page(page_for_character(selected_character));
}

void BaseSystem::set_selected_character(CharacterType type)
{
    selected_character = sanitize_selectable_character(type);
    char_page = selectable_page_by_character(selected_character);
    char_page_max = selectable_character_count;
}

void BaseSystem::set_character_page(int page)
{
    char_page_max = selectable_character_count;
    selected_character = selectable_character_by_page(page);
    char_page = selectable_page_by_character(selected_character);
}

void BaseSystem::cycle_character_page(int delta)
{
    set_character_page(char_page + delta);
}

CharacterType BaseSystem::character_for_page(int page) const
{
    return selectable_character_by_page(page);
}

int BaseSystem::page_for_character(CharacterType type) const
{
    return selectable_page_by_character(type);
}

void BaseSystem::deploy_to_player(Entity player) {
    if (!registry.inventory.has(player)) {
        registry.inventory.emplace(player);
    }
    Inventory& inv = registry.inventory.get(player);
    inv.items.clear();

    for (auto& item : run_backpack.items) {
        if (is_valid_item_id(item.id) && item.quantity > 0) {
            add_item(inv, item.id, item.quantity);
        }
    }
    if (!registry.skillItemInventories.has(player)) {
        registry.skillItemInventories.emplace(player);
    }
    registry.skillItemInventories.get(player) = loadout_skill_items;

}


int BaseSystem::backpack_used() const {
    int total = 0;
    for (auto& item : run_backpack.items) {
        total += item.quantity;
    }
    return total;
}

bool BaseSystem::has_loadout_items() const {
    for (const auto& item : run_backpack.items) {
        if (is_valid_item_id(item.id) && item.quantity > 0) {
            return true;
        }
    }
    return false;
}

bool BaseSystem::can_add_to_backpack(int qty) const {
    return (backpack_used() + qty) <= loadout_capacity;
}

ItemId BaseSystem::get_visible_item_id(bool is_stash, int slot) const {
    const Inventory& src = is_stash ? stash : run_backpack;
    const int src_index = resolve_visible_item_index(src, slot);
    if (src_index < 0 || src_index >= (int)src.items.size()) {
        return ItemId::ITEM_COUNT;
    }
    return src.items[src_index].id;
}

ItemId BaseSystem::get_shop_item_id(int shop_slot) const {
    return shop_slot_to_item(hall_merchant, shop_slot);
}

bool BaseSystem::transfer_one(bool stash_to_bp, int item_index) {
    Inventory& src = stash_to_bp ? stash : run_backpack;
    Inventory& dst = stash_to_bp ? run_backpack : stash;
    int src_index = resolve_visible_item_index(src, item_index);
    if (src_index < 0) return false;

    ItemId id = src.items[src_index].id;
    int transfer_qty = (id == ItemId::Ammo) ? 10 : 1;
    transfer_qty = std::min(transfer_qty, src.items[src_index].quantity);
    if (transfer_qty <= 0) return false;

    if (stash_to_bp && !can_add_to_backpack(transfer_qty)) {
        std::cout << "[LOADOUT] Backpack full!" << std::endl;
        return false;
    }

    int consumed = consume_item(src, id, transfer_qty);
    if (consumed > 0) {
        add_item(dst, id, consumed);
        return true;
    }
    return false;
}

bool BaseSystem::transfer_all(bool stash_to_bp, int item_index) {
    Inventory& src = stash_to_bp ? stash : run_backpack;
    int src_index = resolve_visible_item_index(src, item_index);
    if (src_index < 0) return false;

    ItemId id = src.items[src_index].id;
    int qty = src.items[src_index].quantity;
    if (qty <= 0) return false;

    if (stash_to_bp) {
        int space = loadout_capacity - backpack_used();
        qty = std::min(qty, space);
        if (qty <= 0) {
            std::cout << "[LOADOUT] Backpack full!" << std::endl;
            return false;
            
        }
    }

    int consumed = consume_item(src, id, qty);
    if (consumed > 0) {
        Inventory& dst = stash_to_bp ? run_backpack : stash;
        add_item(dst, id, consumed);
        return true;
    }
    return false;
}

bool BaseSystem::equip_loadout_skill_item(int item_slot, bool from_stash, int skill_slot)
{
    Inventory& source = from_stash ? stash : run_backpack;
    const int src_index = resolve_visible_item_index(source, item_slot);
    if (src_index < 0 || src_index >= (int)source.items.size()) {
        return false;
    }

    if (skill_slot < 0) {
        for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; ++i) {
            if (!loadout_skill_items.slots[i].occupied) {
                skill_slot = i;
                break;
            }
        }
    }

    if (skill_slot < 0 || skill_slot >= SkillItemInventory::MAX_SKILL_ITEMS) {
        return false;
    }

    SkillItemSlot& slot = loadout_skill_items.slots[skill_slot];
    if (slot.occupied) {
        return false;
    }

    const ItemId id = source.items[src_index].id;
    const ItemDefinition& def = get_item_definition(id);
    if (!def.equippable_in_skill_list) {
        return false;
    }

    for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; ++i) {
        if (loadout_skill_items.slots[i].occupied &&
            loadout_skill_items.slots[i].item_id == id) {
            return false;
        }
    }

    if (consume_item(source, id, 1) <= 0) {
        return false;
    }

    slot.item_id = id;
    slot.occupied = true;
    return true;
}

bool BaseSystem::unequip_loadout_skill_item(int skill_slot)
{
    if (skill_slot < 0 || skill_slot >= SkillItemInventory::MAX_SKILL_ITEMS) {
        return false;
    }

    SkillItemSlot& slot = loadout_skill_items.slots[skill_slot];
    if (!slot.occupied) {
        return false;
    }

    add_item(stash, slot.item_id, 1);
    slot = SkillItemSlot{};
    return true;
}


bool BaseSystem::open_context(int slot, bool is_stash, vec2 mouse_pos) {
    (void)mouse_pos;

    ctx_open = false;
    ctx_slot = -1;
    ctx_is_stash = false;
    ctx_is_shop = false;
    ctx_is_skill_slot = false;

    if (current_tab == BaseTab::Shop && !is_stash) {
        if (slot < 0) {
            return false;
        }

        ctx_open = true;
        ctx_slot = slot;
        ctx_is_shop = true;
        return true;
    }

    const Inventory& src = is_stash ? stash : run_backpack;
    int src_index = resolve_visible_item_index(src, slot);
    if (src_index < 0) {
        close_context();
        return false;
    }

    selected_slot = slot;
    selected_is_stash = is_stash;

    ctx_slot = slot;
    ctx_open = true;
    ctx_is_stash = is_stash;
    return true;
}

bool BaseSystem::open_skill_slot_context(int slot)
{
    if (slot < 0 || slot >= SkillItemInventory::MAX_SKILL_ITEMS) {
        close_context();
        return false;
    }

    ctx_open = true;
    ctx_slot = slot;
    ctx_is_stash = false;
    ctx_is_shop = false;
    ctx_is_skill_slot = true;
    return true;
}

bool BaseSystem::open_hover_context(int slot, bool is_stash)
{
    ctx_open = false;
    ctx_slot = -1;
    ctx_is_stash = false;
    ctx_is_shop = false;
    ctx_is_skill_slot = false;

    if (current_tab == BaseTab::Shop && !is_stash) {
        if (get_shop_item_id(slot) == ItemId::ITEM_COUNT) {
            return false;
        }
        ctx_open = true;
        ctx_slot = slot;
        ctx_is_shop = true;
        ctx_is_stash = false;
        return true;
    }

    const Inventory& src = is_stash ? stash : run_backpack;
    const int src_index = resolve_visible_item_index(src, slot);
    if (src_index < 0) {
        return false;
    }

    ctx_open = true;
    ctx_slot = slot;
    ctx_is_stash = is_stash;
    return true;
}

bool BaseSystem::open_hover_skill_slot_context(int slot)
{
    if (slot < 0 || slot >= SkillItemInventory::MAX_SKILL_ITEMS) {
        return false;
    }
    if (!loadout_skill_items.slots[slot].occupied) {
        return false;
    }

    ctx_open = true;
    ctx_slot = slot;
    ctx_is_stash = false;
    ctx_is_shop = false;
    ctx_is_skill_slot = true;
    return true;
}

void BaseSystem::close_context() {
    ctx_slot = -1;
    ctx_open = false;
    ctx_is_skill_slot = false;
}

void BaseSystem::toggle_selection(int slot, bool is_stash)
{
    if (slot < 0) {
        clear_selection();
        return;
    }
    if (selected_slot == slot && selected_is_stash == is_stash) {
        clear_selection();
        return;
    }
    selected_slot = slot;
    selected_is_stash = is_stash;
}

void BaseSystem::clear_selection()
{
    selected_slot = -1;
    selected_is_stash = true;
}


bool BaseSystem::save_stash(SaveSystem& save_sys, int slot_id) {
    for (auto& item : run_backpack.items) {
        if (item.quantity > 0) {
            add_item(stash, item.id, item.quantity);
        }
    }
    run_backpack.items.clear();

    Entity tmp = Entity();
    Inventory& inv = registry.inventory.emplace(tmp);
    inv.items = stash.items;
    inv.capacity = stash.capacity;

    save_sys.stage1_clear = stage1_clear;
    save_sys.stage2_clear = stage2_clear;
    bool ok = save_sys.save(tmp, slot_id);
    registry.remove_all_components_of(tmp);
    return ok;
}

bool BaseSystem::save_stash_only(SaveSystem& save_sys, int slot_id) {
    Entity tmp = Entity();
    Inventory& inv = registry.inventory.emplace(tmp);
    inv.items = stash.items;
    inv.capacity = stash.capacity;

    save_sys.stage1_clear = stage1_clear;
    save_sys.stage2_clear = stage2_clear;
    bool ok = save_sys.save(tmp, slot_id);
    registry.remove_all_components_of(tmp);
    return ok;
}

bool BaseSystem::load_stash(SaveSystem& save_sys, int slot_id) {
    Entity tmp = Entity();
    registry.inventory.emplace(tmp);
    bool ok = save_sys.load(tmp, slot_id);
    if (ok && registry.inventory.has(tmp)) {
        stash.items = registry.inventory.get(tmp).items;
        stash.capacity = 300;
        stage1_clear = save_sys.stage1_clear;
        stage2_clear = save_sys.stage2_clear;
    }
    registry.remove_all_components_of(tmp);
    return ok;
}

bool BaseSystem::buy_quantity(int shop_slot, int quantity) {
    if (quantity <= 0) {
        std::cout << "[SHOP] buy_quantity: invalid quantity " << quantity << "\n";
        return false;
    }
    if (!trading_system) {
        std::cout << "[SHOP] buy_quantity: trading_system == nullptr\n";
        return false;
    }
    if (!registry.canTrade.has(hall_merchant)) {
        std::cout << "[SHOP] buy_quantity: hall_merchant has no CanTrade\n";
        return false;
    }

    ItemId id = shop_slot_to_item(hall_merchant, shop_slot);
    if (id == ItemId::ITEM_COUNT) {
        std::cout << "[SHOP] buy_quantity: empty/invalid shop slot " << shop_slot << "\n";
        return false;
    }

    TradeRequests req;
    req.player = ensure_trade_proxy_player();
    req.merchant = hall_merchant;
    req.action = TradeAction::Buy;
    req.item_id = id;
    req.quantity = quantity;
    req.inventory_override = &stash;

    TradeResult r = trading_system->try_trade_hall(req);
    if (!r.success) {
        std::cout << "[SHOP] buy_quantity failed: " << r.reason << "\n";
        return false;
    }

    return true;
}

bool BaseSystem::buy_one(int shop_slot) {
    return buy_quantity(shop_slot, 1);
}

bool BaseSystem::buy_ten(int shop_slot) {
    return buy_quantity(shop_slot, 10);
}

bool BaseSystem::buy_all(int shop_slot) {
    // haven't support this
    return false;
}

bool BaseSystem::sell_quantity(int stash_slot, int quantity) {
    if (quantity <= 0) {
        std::cout << "[SHOP] sell_quantity: invalid quantity " << quantity << "\n";
        return false;
    }
    if (!trading_system) {
        std::cout << "[SHOP] sell_quantity: trading_system == nullptr\n";
        return false;
    }
    if (!registry.canTrade.has(hall_merchant)) {
        std::cout << "[SHOP] sell_quantity: hall_merchant missing CanTrade\n";
        return false;
    }

    int idx = resolve_visible_item_index(stash, stash_slot);
    if (idx < 0) {
        std::cout << "[SHOP] sell_quantity: empty/ invalid stash slot " << stash_slot << "\n";
        return false;
    }

    ItemId id = stash.items[idx].id;
    if (id == ItemId::Gold) {
        std::cout << "[SHOP] sell_quantity: refuse to sell Gold\n";
        return false;
    }

    TradeRequests req;
    req.player = ensure_trade_proxy_player();
    req.merchant = hall_merchant;
    req.action = TradeAction::Sell;
    req.item_id = id;
    req.quantity = quantity;
    req.inventory_override = &stash;

    TradeResult r = trading_system->try_trade_hall(req);
    if (!r.success) {
        std::cout << "[SHOP] sell_quantity failed: " << r.reason << "\n";
        return false;
    }

    return true;
}

bool BaseSystem::sell_one(int stash_slot) {
    return sell_quantity(stash_slot, 1);
}

bool BaseSystem::sell_ten(int stash_slot) {
    return sell_quantity(stash_slot, 10);
}

bool BaseSystem::sell_all(int stash_slot) {
    if (!trading_system) {
        std::cout << "[SHOP] sell_all: trading_system == nullptr\n";
        return false;
    }
    if (!registry.canTrade.has(hall_merchant)) {
        std::cout << "[SHOP] sell_all: hall_merchant has no CanTrade\n";
        return false;
    }

    int idx = resolve_visible_item_index(stash, stash_slot);
    if (idx < 0) {
        std::cout << "[SHOP] sell_all: empty/invalid stash slot " << stash_slot << "\n";
        return false;
    }

    ItemId id = stash.items[idx].id;
    int qty = stash.items[idx].quantity;

    if (id == ItemId::Gold) {
        std::cout << "[SHOP] sell_all: refuse to sell Gold\n";
        return false;
    }
    if (qty <= 0) 
        return false;

    TradeRequests req;
    req.player = ensure_trade_proxy_player();
    req.merchant = hall_merchant;
    req.action = TradeAction::Sell;
    req.item_id = id;
    req.quantity = qty;
    req.inventory_override = &stash;

    TradeResult r = trading_system->try_trade_hall(req);
    if (!r.success) {
        std::cout << "[SHOP] sell_all failed: " << r.reason << "\n";
        return false;
    }

    return true;
}


BaseScreenState BaseSystem::build_state() const {
    BaseScreenState s;
    s.mode = BaseScreenMode::LegacyFullBase;
    s.tab = current_tab;
    s.char_page = char_page;
    s.char_page_max = char_page_max;
    s.selected_character = selected_character;
    s.stash = const_cast<Inventory*>(&stash);
    s.run_backpack = const_cast<Inventory*>(&run_backpack);
    s.loadout_skill_items = const_cast<SkillItemInventory*>(&loadout_skill_items);
    s.loadout_capacity = loadout_capacity;
    s.deploy_enabled = has_loadout_items();
    s.ctx_slot = ctx_slot;
    s.ctx_open = ctx_open;
    s.ctx_is_stash = ctx_is_stash;
    s.ctx_is_skill_slot = ctx_is_skill_slot;
    s.selected_slot = selected_slot;
    s.selected_is_stash = selected_is_stash;
    s.hall_merchant = hall_merchant;
    return s;
}

void BaseSystem::mark_stage_cleared(const std::string& level_path)
{
    if (level_path == "data/levels/level.txt") 
    {
        stage1_clear = true;
    } else if (level_path == "data/levels/level2.txt") 
    {
        stage2_clear = true;
    }
}
