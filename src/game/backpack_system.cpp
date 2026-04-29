#include "game/backpack_system.hpp"
#include "game/item.hpp"
#include "game/registry.hpp"
#include "engine/render/render_system.hpp"

#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstring>

void BackpackSystem::init(GLFWwindow *window_arg)
{
    this->window = window_arg;
    pending_return_to_base = false;
    invalidate_ui_cache();
    std::memset(slot_to_item_index, -1, sizeof(slot_to_item_index));
}

void BackpackSystem::open(Entity player, GAME_SCREEN_ID screen)
{
    if (is_opened)
        return;
    if (ui_created && !is_ui_alive())
    {
        invalidate_ui_cache();
    }
    current_screen = screen;
    is_opened = true;
    cached_player = player;
    has_cached_player = true;
    creat_backpack_ui();
    set_screen(current_screen);
    set_visible(true);
    sync_data();
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

void BackpackSystem::close(GAME_SCREEN_ID screen)
{
    if (!is_opened)
        return;
    current_screen = screen;
    is_opened = false;
    reset_interaction();
    set_visible(false);
    has_cached_player = false;
    const int cursor_mode = (current_screen == GAME_SCREEN_ID::PLAYING_SCREEN)
        ? GLFW_CURSOR_HIDDEN
        : GLFW_CURSOR_NORMAL;
    glfwSetInputMode(window, GLFW_CURSOR, cursor_mode);
}

void BackpackSystem::toggle(Entity player, GAME_SCREEN_ID screen)
{
    if (is_opened)
        close(screen);
    else
        open(player, screen);
}

bool BackpackSystem::is_open() const
{
    return is_opened;
}

bool BackpackSystem::handle_escape()
{
    if (inspect_overlay_ui.is_open())
    {
        close_inspect_modal();
        return true;
    }

    if (context_menu_open)
    {
        close_context_menu();
        return true;
    }

    return false;
}

bool BackpackSystem::consume_return_to_base_request()
{
    const bool requested = pending_return_to_base;
    pending_return_to_base = false;
    return requested;
}

bool BackpackSystem::is_ui_alive() const
{
    if (!ui_created)
        return false;

    if (backpack_entities.empty())
        return false;

    if (!registry.uiComponents.has(capacity_label_entity))
        return false;
    if (!registry.uiComponents.has(highlight_entity))
        return false;
    if (!registry.uiComponents.has(selection_entity))
        return false;
    if (!registry.uiComponents.has(context_bg))
        return false;
    if (!registry.uiComponents.has(context_use))
        return false;
    if (!registry.uiComponents.has(context_inspect))
        return false;
    if (!registry.uiComponents.has(context_drop_one))
        return false;
    if (!registry.uiComponents.has(context_drop_all))
        return false;
    if (!registry.uiComponents.has(context_fill_one))
        return false;
    if (!registry.uiComponents.has(context_fill_all))
        return false;
    if (!registry.uiComponents.has(feedback_text))
        return false;
    if (inspect_overlay_ui.has_created_ui() && !inspect_overlay_ui.is_ui_alive())
        return false;

    for (const ItemSlot& slot : item_slots)
    {
        if (!registry.uiComponents.has(slot.cell_bg) ||
            !registry.uiComponents.has(slot.icon) ||
            !registry.uiComponents.has(slot.qty_text))
        {
            return false;
        }
    }

    for (const PassiveSkillSlotUi& slot : passive_skill_slots)
    {
        if (!registry.uiComponents.has(slot.frame) ||
            !registry.uiComponents.has(slot.cell_bg) ||
            !registry.uiComponents.has(slot.icon))
        {
            return false;
        }
    }

    return true;
}

void BackpackSystem::invalidate_ui_cache()
{
    ui_created = false;
    pending_return_to_base = false;
    backpack_entities.clear();
    capacity_label_entity = Entity();
    highlight_entity = Entity();
    selection_entity = Entity();
    context_bg = Entity();
    context_use = Entity();
    context_inspect = Entity();
    context_drop_one = Entity();
    context_drop_all = Entity();
    context_fill_one = Entity();
    context_fill_all = Entity();
    feedback_text = Entity();
    context_hovered = BackpackContextAction::None;
    inspect_overlay_ui.invalidate();

    for (ItemSlot& slot : item_slots)
    {
        slot.cell_bg = Entity();
        slot.icon = Entity();
        slot.qty_text = Entity();
    }

    for (PassiveSkillSlotUi& slot : passive_skill_slots)
    {
        slot.frame = Entity();
        slot.cell_bg = Entity();
        slot.icon = Entity();
    }

    std::memset(slot_to_item_index, -1, sizeof(slot_to_item_index));
}

void BackpackSystem::creat_backpack_ui()
{
    if (ui_created)
        return;
    ui_created = true;

    auto add_bp = [&](Entity e)
    { backpack_entities.push_back(e); };

    float w = WINDOW_WIDTH_PX;
    float h = WINDOW_HEIGHT_PX;

    // white divider bar
    {
        Entity divider = Entity();
        Motion &m = registry.motions.emplace(divider);
        float divider_x = w * 0.5f;
        float divider_y = h * 0.55f;
        float divider_length = h * 0.5f;
        m.position = vec2(divider_x, divider_y);
        m.scale = vec2(2, divider_length);
        registry.renderRequests.insert(divider, {TEXTURE_ASSET_ID::UI_WHITE,
                                                 EFFECT_ASSET_ID::TEXTURED,
                                                 GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &ui = registry.uiComponents.emplace(divider);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 13;
        ui.visible = false;
        add_bp(divider);
    }

    // dim overlay
    {
        Entity overlay = Entity();
        Motion &m = registry.motions.emplace(overlay);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w, h);
        registry.renderRequests.insert(overlay, {TEXTURE_ASSET_ID::UI_BLACK_50,
                                                 EFFECT_ASSET_ID::TEXTURED,
                                                 GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &ui = registry.uiComponents.emplace(overlay);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 10;
        ui.visible = false;
        add_bp(overlay);
    }

    // background
    {
        Entity bg = Entity();
        Motion &m = registry.motions.emplace(bg);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w * 0.85f, h * 0.75f);
        registry.renderRequests.insert(bg, {TEXTURE_ASSET_ID::UI_PANEL_DARK,
                                            EFFECT_ASSET_ID::TEXTURED,
                                            GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &ui = registry.uiComponents.emplace(bg);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 11;
        ui.visible = false;
        add_bp(bg);
    }

    //"backpack"
    {
        Entity e = Entity();
        Motion &m = registry.motions.emplace(e);
        m.position = vec2(w * 0.4f, h * 0.2f);
        UIComponent &ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 12;
        ui.visible = false;
        UIText &lbl = registry.uiTexts.emplace(e);
        lbl.text = "Backpack";
        lbl.color = vec3(1.f, 1.f, 1.f);
        lbl.scale = 0.7f;
        add_bp(e);
    }

    // capacity holder
    {
        Entity e = Entity();
        Motion &m = registry.motions.emplace(e);
        m.position = vec2(w * 0.66f, h * 0.24f);
        UIComponent &ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 12;
        ui.visible = false;
        UIText &lbl = registry.uiTexts.emplace(e);
        lbl.text = "Capacity: 0 / 0";
        lbl.color = vec3(0.8f, 0.8f, 0.8f);
        lbl.scale = 0.4f;
        capacity_label_entity = e;
        add_bp(e);
    }

    // player image
    {
        Entity e = Entity();
        Motion &m = registry.motions.emplace(e);
        m.position = vec2(w * 0.285f, h * 0.5f);
        m.scale = vec2(100.f, 250.f);

        CharacterType ctype = CharacterType::Prototype;
        if (registry.characterIdentities.has(e))
            ctype = registry.characterIdentities.get(e).type;
        
        registry.renderRequests.insert(e, {get_character_texture(ctype, CharacterAnimState::Standing, 0),
                                           EFFECT_ASSET_ID::TEXTURED,
                                           GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ui.z_index = 13;
        ui.visible = false;
        add_bp(e);
    }

    // item gird
    grid_left = w * 0.55f;
    grid_top = h * 0.3f;
    cell_size = 56.f;
    cell_pad = 4.f;

    // passive skill display
    {
        const float slot_x = w * 0.45f;
        const float slot_start_y = h * 0.4f;
        const float slot_gap = 14.f;
        const float icon_size = cell_size - 12.f;

        for (int i = 0; i < PASSIVE_SLOT_COUNT; ++i)
        {
            const float cy = slot_start_y + i * (cell_size + slot_gap);

            Entity frame = Entity();
            Motion &fm = registry.motions.emplace(frame);
            fm.position = vec2(slot_x, cy);
            fm.scale = vec2(cell_size + 6.f, cell_size + 6.f);
            registry.renderRequests.insert(frame, {TEXTURE_ASSET_ID::UI_HIGHLIGHT,
                                                   EFFECT_ASSET_ID::TEXTURED,
                                                   GEOMETRY_BUFFER_ID::SPRITE});
            UIComponent &fu = registry.uiComponents.emplace(frame);
            fu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            fu.z_index = 12;
            fu.visible = false;
            add_bp(frame);

            Entity bg = Entity();
            Motion &bm = registry.motions.emplace(bg);
            bm.position = vec2(slot_x, cy);
            bm.scale = vec2(cell_size, cell_size);
            registry.renderRequests.insert(bg, {TEXTURE_ASSET_ID::UI_GRAY,
                                                EFFECT_ASSET_ID::TEXTURED,
                                                GEOMETRY_BUFFER_ID::SPRITE});
            UIComponent &bu = registry.uiComponents.emplace(bg);
            bu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            bu.z_index = 13;
            bu.visible = false;
            add_bp(bg);

            Entity icon = Entity();
            Motion &im = registry.motions.emplace(icon);
            im.position = vec2(slot_x, cy);
            im.scale = vec2(icon_size, icon_size);
            registry.renderRequests.insert(icon, {TEXTURE_ASSET_ID::ITEM_GOLD,
                                                  EFFECT_ASSET_ID::TEXTURED,
                                                  GEOMETRY_BUFFER_ID::SPRITE});
            UIComponent &iu = registry.uiComponents.emplace(icon);
            iu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            iu.z_index = 14;
            iu.visible = false;
            add_bp(icon);

            passive_skill_slots[i] = {frame, bg, icon};
        }
    }

    for (int row = 0; row < GRID_ROWS; row++)
    {
        for (int col = 0; col < GRID_COLS; col++)
        {
            int idx = row * GRID_COLS + col;
            float cx = grid_left + col * (cell_size + cell_pad) + cell_size / 2.f;
            float cy = grid_top + row * (cell_size + cell_pad) + cell_size / 2.f;

            Entity bg = Entity();
            Motion &bm = registry.motions.emplace(bg);
            bm.position = vec2(cx, cy);
            bm.scale = vec2(cell_size, cell_size);
            registry.renderRequests.insert(bg, {TEXTURE_ASSET_ID::UI_GRAY,
                                                EFFECT_ASSET_ID::TEXTURED,
                                                GEOMETRY_BUFFER_ID::SPRITE});
            UIComponent &bu = registry.uiComponents.emplace(bg);
            bu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            bu.z_index = 13;
            bu.visible = false;
            add_bp(bg);

            Entity icon = Entity();
            Motion &im = registry.motions.emplace(icon);
            im.position = vec2(cx, cy);
            im.scale = vec2(cell_size - 12.f, cell_size - 12.f);
            registry.renderRequests.insert(icon, {TEXTURE_ASSET_ID::ITEM_GOLD,
                                                  EFFECT_ASSET_ID::TEXTURED,
                                                  GEOMETRY_BUFFER_ID::SPRITE});
            UIComponent &iu = registry.uiComponents.emplace(icon);
            iu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            iu.z_index = 14;
            iu.visible = false;
            add_bp(icon);

            Entity qt = Entity();
            Motion &qm = registry.motions.emplace(qt);
            qm.position = vec2(cx + cell_size * 0.18f, cy + cell_size * 0.32f);
            UIComponent &qu = registry.uiComponents.emplace(qt);
            qu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
            qu.z_index = 15;
            qu.visible = false;
            UIText &ql = registry.uiTexts.emplace(qt);
            ql.text = "";
            ql.color = vec3(1.f, 1.f, 1.f);
            ql.scale = 0.3f;
            add_bp(qt);

            item_slots[idx] = {bg, icon, qt};
        }
    }

    // hover
    {
        highlight_entity = Entity();
        Motion &hm = registry.motions.emplace(highlight_entity);
        hm.position = vec2(-500.f, -500.f);
        hm.scale = vec2(cell_size + 2.f, cell_size + 2.f);
        registry.renderRequests.insert(highlight_entity, {TEXTURE_ASSET_ID::UI_HIGHLIGHT,
                                                          EFFECT_ASSET_ID::TEXTURED,
                                                          GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &hu = registry.uiComponents.emplace(highlight_entity);
        hu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        hu.z_index = 12;
        hu.visible = false;
    }

    hovered_slot = -1;
    selected_slot = -1;

    // red selection
    {
        selection_entity = Entity();
        Motion &sm = registry.motions.emplace(selection_entity);
        sm.position = vec2(-500.f, -500.f);
        sm.scale = vec2(cell_size + 4.f, cell_size + 4.f);
        registry.renderRequests.insert(selection_entity, {TEXTURE_ASSET_ID::UI_RED,
                                                          EFFECT_ASSET_ID::TEXTURED,
                                                          GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &su = registry.uiComponents.emplace(selection_entity);
        su.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        su.z_index = 12;
        su.visible = false;
    }

    {
        float cmW = context_btn_w;
        float cmH = context_btn_h * 4 + 12.f;
        context_bg = Entity();
        Motion &cbm = registry.motions.emplace(context_bg);
        cbm.position = vec2(-500.f, -500.f);
        cbm.scale = vec2(cmW, cmH);
        registry.renderRequests.insert(context_bg, {TEXTURE_ASSET_ID::UI_WHITE,
                                                    EFFECT_ASSET_ID::TEXTURED,
                                                    GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &cbu = registry.uiComponents.emplace(context_bg);
        cbu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        cbu.z_index = 18;
        cbu.visible = false;

        context_fill_one = Entity();
        Motion &f1m = registry.motions.emplace(context_fill_one);
        f1m.position = vec2(-510.f, -510.f);
        f1m.scale = vec2(0.f, context_btn_h);
        registry.renderRequests.insert(context_fill_one, {TEXTURE_ASSET_ID::UI_HIGHLIGHT,
                                                          EFFECT_ASSET_ID::TEXTURED,
                                                          GEOMETRY_BUFFER_ID::SPRITE});
        UIComponent &f1u = registry.uiComponents.emplace(context_fill_one);
        f1u.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        f1u.z_index = 19;
        f1u.visible = false;

        context_fill_all = Entity();
        Motion &f2m = registry.motions.emplace(context_fill_all);
        f2m.position = vec2(-510.f, -510.f);
        f2m.scale = vec2(0.f, context_btn_h);
        registry.renderRequests.insert(context_fill_all, {TEXTURE_ASSET_ID::UI_HIGHLIGHT,
                                                          EFFECT_ASSET_ID::TEXTURED,
                                                          GEOMETRY_BUFFER_ID::SPRITE});

        UIComponent &f2u = registry.uiComponents.emplace(context_fill_all);
        f2u.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        f2u.z_index = 19;
        f2u.visible = false;

        context_use = Entity();
        Motion &um = registry.motions.emplace(context_use);
        um.position = vec2(-500.f, -500.f);
        UIComponent &uu = registry.uiComponents.emplace(context_use);
        uu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        uu.z_index = 19;
        uu.visible = false;
        UIText &ut = registry.uiTexts.emplace(context_use);
        ut.text = "Use";
        ut.color = vec3(0.1f, 0.1f, 0.1f);
        ut.scale = 0.32f;

        context_inspect = Entity();
        Motion &im = registry.motions.emplace(context_inspect);
        im.position = vec2(-500.f, -500.f);
        UIComponent &iu = registry.uiComponents.emplace(context_inspect);
        iu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        iu.z_index = 19;
        iu.visible = false;
        UIText &it = registry.uiTexts.emplace(context_inspect);
        it.text = "Inspect";
        it.color = vec3(0.1f, 0.1f, 0.1f);
        it.scale = 0.32f;

        context_drop_one = Entity();
        Motion &d1m = registry.motions.emplace(context_drop_one);
        d1m.position = vec2(-500.f, -500.f);
        UIComponent &d1u = registry.uiComponents.emplace(context_drop_one);
        d1u.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        d1u.z_index = 19;
        d1u.visible = false;
        UIText &d1t = registry.uiTexts.emplace(context_drop_one);
        d1t.text = "Drop One";
        d1t.color = vec3(0.1f, 0.1f, 0.1f);
        d1t.scale = 0.32f;

        context_drop_all = Entity();
        Motion &dam = registry.motions.emplace(context_drop_all);
        dam.position = vec2(-500.f, -500.f);
        UIComponent &dau = registry.uiComponents.emplace(context_drop_all);
        dau.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        dau.z_index = 19;
        dau.visible = false;
        UIText &dat = registry.uiTexts.emplace(context_drop_all);
        dat.text = "Drop All";
        dat.color = vec3(0.1f, 0.1f, 0.1f);
        dat.scale = 0.32f;
    }

    // feedback text
    {
        feedback_text = Entity();
        Motion &ftm = registry.motions.emplace(feedback_text);
        ftm.position = vec2(w * 0.66f, h * 0.75f);
        UIComponent &ftu = registry.uiComponents.emplace(feedback_text);
        ftu.screen_id = GAME_SCREEN_ID::PLAYING_SCREEN;
        ftu.z_index = 20;
        ftu.visible = false;
        UIText &ftt = registry.uiTexts.emplace(feedback_text);
        ftt.text = "";
        ftt.color = vec3(0.3f, 1.f, 0.3f);
        ftt.scale = 0.32f;
    }

    context_menu_open = false;
    context_slot = -1;
    context_hovered = BackpackContextAction::None;
    hold_active = false;
    hold_action = DropAction::None;
    hold_elapsed_ms = 0.f;
    feedback_timer_ms = 0.f;
    std::memset(slot_to_item_index, -1, sizeof(slot_to_item_index));
}

void BackpackSystem::set_visible(bool visible)
{
    for (Entity e : backpack_entities)
    {
        if (registry.uiComponents.has(e))
        {
            registry.uiComponents.get(e).visible = visible;
        }
    }
}

void BackpackSystem::set_screen(GAME_SCREEN_ID screen)
{
    current_screen = screen;

    auto update_screen_id = [&](Entity entity) {
        if (registry.uiComponents.has(entity)) {
            registry.uiComponents.get(entity).screen_id = screen;
        }
    };

    for (Entity entity : backpack_entities) {
        update_screen_id(entity);
    }

    update_screen_id(highlight_entity);
    update_screen_id(selection_entity);
    update_screen_id(context_bg);
    update_screen_id(context_use);
    update_screen_id(context_inspect);
    update_screen_id(context_drop_one);
    update_screen_id(context_drop_all);
    update_screen_id(context_fill_one);
    update_screen_id(context_fill_all);
    update_screen_id(feedback_text);
    inspect_overlay_ui.set_screen(screen);
}

void BackpackSystem::show_feedback(const std::string& text, vec3 color, float duration_ms)
{
    if (registry.uiTexts.has(feedback_text))
    {
        registry.uiTexts.get(feedback_text).text = text;
        registry.uiTexts.get(feedback_text).color = color;
    }
    if (registry.uiComponents.has(feedback_text))
    {
        registry.uiComponents.get(feedback_text).visible = true;
    }
    feedback_timer_ms = duration_ms;
}

void BackpackSystem::sync_data()
{
    if (!ui_created)
        return;
    if (!has_cached_player)
        return;
    if (!registry.inventory.has(cached_player))
        return;

    Inventory &inv = registry.inventory.get(cached_player);

    int total_qty = 0;
    for (const auto &item : inv.items)
        total_qty += item.quantity;
    if (registry.uiTexts.has(capacity_label_entity))
    {
        registry.uiTexts.get(capacity_label_entity).text =
            "Capacity: " + std::to_string(total_qty) + " / " + std::to_string(inv.capacity);
    }

    std::memset(slot_to_item_index, -1, sizeof(slot_to_item_index));
    int slot = 0;
    for (int i = 0; i < (int)inv.items.size(); i++)
    {
        if (slot >= MAX_SLOTS)
            break;
        if (inv.items[i].quantity <= 0)
            continue;
        const ItemDefinition &def = get_item_definition(inv.items[i].id);

        slot_to_item_index[slot] = i;

        ItemSlot &s = item_slots[slot];
        if (registry.uiComponents.has(s.icon))
        {
            registry.uiComponents.get(s.icon).visible = true;
        }
        if (registry.renderRequests.has(s.icon))
        {
            registry.renderRequests.get(s.icon).used_texture = def.texture;
        }
        if (registry.uiComponents.has(s.qty_text))
        {
            registry.uiComponents.get(s.qty_text).visible = true;
        }
        if (registry.uiTexts.has(s.qty_text))
        {
            registry.uiTexts.get(s.qty_text).text = std::to_string(inv.items[i].quantity);
        }
        slot++;
    }

    for (int i = slot; i < MAX_SLOTS; i++)
    {
        ItemSlot &s = item_slots[i];
        if (registry.uiComponents.has(s.icon))
        {
            registry.uiComponents.get(s.icon).visible = false;
        }
        if (registry.uiComponents.has(s.qty_text))
        {
            registry.uiComponents.get(s.qty_text).visible = false;
        }
        if (registry.uiTexts.has(s.qty_text))
        {
            registry.uiTexts.get(s.qty_text).text = "";
        }
    }

    const SkillItemInventory* skill_inv = nullptr;
    if (registry.skillItemInventories.has(cached_player))
    {
        skill_inv = &registry.skillItemInventories.get(cached_player);
    }

    for (int i = 0; i < PASSIVE_SLOT_COUNT; ++i)
    {
        const bool occupied = skill_inv != nullptr && skill_inv->slots[i].occupied;
        const ItemId item_id = occupied ? skill_inv->slots[i].item_id : ItemId::None;

        PassiveSkillSlotUi& slot_ui = passive_skill_slots[i];

        if (registry.uiComponents.has(slot_ui.frame))
        {
            registry.uiComponents.get(slot_ui.frame).visible = occupied;
        }
        if (registry.uiComponents.has(slot_ui.icon))
        {
            registry.uiComponents.get(slot_ui.icon).visible = occupied;
        }
        if (occupied && registry.renderRequests.has(slot_ui.icon))
        {
            registry.renderRequests.get(slot_ui.icon).used_texture =
                get_item_definition(item_id).texture;
        }
    }
}

int BackpackSystem::selectable_grid_slot_at(vec2 mouse)
{
    for (int row = 0; row < GRID_ROWS; row++)
    {
        for (int col = 0; col < GRID_COLS; col++)
        {
            float x0 = grid_left + col * (cell_size + cell_pad);
            float y0 = grid_top + row * (cell_size + cell_pad);
            if (mouse.x >= x0 && mouse.x <= x0 + cell_size &&
                mouse.y >= y0 && mouse.y <= y0 + cell_size)
            {
                return row * GRID_COLS + col;
            }
        }
    }
    return -1;
}

int BackpackSystem::selectable_passive_skill_slot_at(vec2 mouse) const
{
    for (int i = 0; i < PASSIVE_SLOT_COUNT; ++i)
    {
        const PassiveSkillSlotUi& slot = passive_skill_slots[i];
        if (!registry.uiComponents.has(slot.icon) ||
            !registry.uiComponents.get(slot.icon).visible ||
            !registry.motions.has(slot.cell_bg))
        {
            continue;
        }

        const Motion& motion = registry.motions.get(slot.cell_bg);
        const float half_w = std::abs(motion.scale.x) * 0.5f;
        const float half_h = std::abs(motion.scale.y) * 0.5f;

        if (mouse.x >= motion.position.x - half_w &&
            mouse.x <= motion.position.x + half_w &&
            mouse.y >= motion.position.y - half_h &&
            mouse.y <= motion.position.y + half_h)
        {
            return i;
        }
    }
    return -1;
}

BackpackContextAction BackpackSystem::selectable_context_action_at(vec2 mouse)
{
    if (!context_menu_open)
        return BackpackContextAction::None;
    float x0 = context_menu_x;
    float y0 = context_menu_y;
    if (mouse.x < x0 || mouse.x > x0 + context_btn_w)
    {
        return BackpackContextAction::None;
    }

    for (int row = 0; row < 4; ++row) {
        float row_top = y0 + row * (context_btn_h + 4.f);
        if (mouse.y >= row_top && mouse.y <= row_top + context_btn_h) {
            return static_cast<BackpackContextAction>(row);
        }
    }
    return BackpackContextAction::None;
}

void BackpackSystem::open_context_menu(int slot, vec2 pos)
{
    context_menu_open = true;
    context_slot = slot;
    context_hovered = BackpackContextAction::None;
    cancel_hold();

    context_menu_x = pos.x;
    context_menu_y = pos.y;

    float cmH = context_btn_h * 4.f + 12.f;
    if (registry.motions.has(context_bg))
    {
        registry.motions.get(context_bg).position =
            vec2(context_menu_x + context_btn_w / 2.f, context_menu_y + cmH / 2.f);
    }
    if (registry.uiComponents.has(context_bg))
        registry.uiComponents.get(context_bg).visible = true;

    auto row_center = [&](int row) {
        return context_menu_y + row * (context_btn_h + 4.f) + context_btn_h * 0.5f;
    };

    if (registry.motions.has(context_fill_one))
    {
        registry.motions.get(context_fill_one).position = vec2(context_menu_x, row_center(2));
        registry.motions.get(context_fill_one).scale = vec2(0.f, context_btn_h);
    }
    if (registry.uiComponents.has(context_fill_one))
        registry.uiComponents.get(context_fill_one).visible = true;
    if (registry.motions.has(context_fill_all))
    {
        registry.motions.get(context_fill_all).position = vec2(context_menu_x, row_center(3));
        registry.motions.get(context_fill_all).scale = vec2(0.f, context_btn_h);
    }
    if (registry.uiComponents.has(context_fill_all))
        registry.uiComponents.get(context_fill_all).visible = true;

    if (registry.motions.has(context_use))
    {
        registry.motions.get(context_use).position =
            vec2(context_menu_x + 10.f, context_menu_y + context_btn_h * 0.4f);
    }
    if (registry.uiComponents.has(context_use))
        registry.uiComponents.get(context_use).visible = true;

    float y1 = context_menu_y + context_btn_h + 4.f;
    if (registry.motions.has(context_inspect))
    {
        registry.motions.get(context_inspect).position =
            vec2(context_menu_x + 10.f, y1 + context_btn_h * 0.4f);
    }
    if (registry.uiComponents.has(context_inspect))
        registry.uiComponents.get(context_inspect).visible = true;

    float y2 = y1 + context_btn_h + 4.f;
    if (registry.motions.has(context_drop_one))
    {
        registry.motions.get(context_drop_one).position =
            vec2(context_menu_x + 10.f, y2 + context_btn_h * 0.4f);
    }
    if (registry.uiComponents.has(context_drop_one))
        registry.uiComponents.get(context_drop_one).visible = true;

    float y3 = y2 + context_btn_h + 4.f;
    if (registry.motions.has(context_drop_all))
    {
        registry.motions.get(context_drop_all).position =
            vec2(context_menu_x + 10.f, y3 + context_btn_h * 0.4f);
    }
    if (registry.uiComponents.has(context_drop_all))
        registry.uiComponents.get(context_drop_all).visible = true;
}

void BackpackSystem::close_context_menu()
{
    context_menu_open = false;
    context_slot = -1;
    context_hovered = BackpackContextAction::None;
    cancel_hold();
    const vec3 normal_color(0.1f, 0.1f, 0.1f);
    if (registry.uiTexts.has(context_use))
        registry.uiTexts.get(context_use).color = normal_color;
    if (registry.uiTexts.has(context_inspect))
        registry.uiTexts.get(context_inspect).color = normal_color;
    if (registry.uiTexts.has(context_drop_one))
        registry.uiTexts.get(context_drop_one).color = normal_color;
    if (registry.uiTexts.has(context_drop_all))
        registry.uiTexts.get(context_drop_all).color = normal_color;
    if (registry.uiComponents.has(context_bg))
        registry.uiComponents.get(context_bg).visible = false;
    if (registry.uiComponents.has(context_use))
        registry.uiComponents.get(context_use).visible = false;
    if (registry.uiComponents.has(context_inspect))
        registry.uiComponents.get(context_inspect).visible = false;
    if (registry.uiComponents.has(context_drop_one))
        registry.uiComponents.get(context_drop_one).visible = false;
    if (registry.uiComponents.has(context_drop_all))
        registry.uiComponents.get(context_drop_all).visible = false;
    if (registry.uiComponents.has(context_fill_one))
        registry.uiComponents.get(context_fill_one).visible = false;
    if (registry.uiComponents.has(context_fill_all))
        registry.uiComponents.get(context_fill_all).visible = false;
}

void BackpackSystem::start_hold(DropAction action)
{
    hold_active = true;
    hold_action = action;
    hold_elapsed_ms = 0.f;
}

void BackpackSystem::cancel_hold()
{
    hold_active = false;
    hold_elapsed_ms = 0.f;
    if (registry.motions.has(context_fill_one))
        registry.motions.get(context_fill_one).scale.x = 0.f;
    if (registry.motions.has(context_fill_all))
        registry.motions.get(context_fill_all).scale.x = 0.f;
    if (registry.uiTexts.has(context_drop_one))
    {
        registry.uiTexts.get(context_drop_one).text = "Drop One";
        registry.uiTexts.get(context_drop_one).color = vec3(0.1f, 0.1f, 0.1f);
    }
    if (registry.uiTexts.has(context_drop_all))
    {
        registry.uiTexts.get(context_drop_all).text = "Drop All";
        registry.uiTexts.get(context_drop_all).color = vec3(0.1f, 0.1f, 0.1f);
    }
    hold_action = DropAction::None;
}

void BackpackSystem::execute_use()
{
    if (context_slot < 0 || !has_cached_player || !registry.inventory.has(cached_player))
    {
        close_context_menu();
        return;
    }

    const int item_idx = slot_to_item_index[context_slot];
    if (item_idx < 0)
    {
        close_context_menu();
        return;
    }

    Inventory& inv = registry.inventory.get(cached_player);
    if (item_idx >= (int)inv.items.size())
    {
        close_context_menu();
        return;
    }

    const ItemId item_id = inv.items[item_idx].id;
    const ItemDefinition& def = get_item_definition(item_id);

    if (item_id == ItemId::HomewardBone && current_screen != GAME_SCREEN_ID::PLAYING_SCREEN)
    {
        std::cout << "Cannot use this item" << std::endl;
        show_feedback("Cannot use this item", vec3(1.f, 0.45f, 0.45f));
        close_context_menu();
        return;
    }

    const ItemUseResult result = try_use_item(cached_player, item_id);

    if (result == ItemUseResult::Success)
    {
        const std::string message = "Used " + std::string(def.name);
        std::cout << message << std::endl;
        show_feedback(message);
        sync_data();
        if (context_slot >= 0 && slot_to_item_index[context_slot] < 0)
        {
            selected_slot = -1;
        }
    }
    else if (result == ItemUseResult::RequestReturnToBase)
    {
        const std::string message = "Returned to base";
        std::cout << message << std::endl;
        show_feedback(message);
        sync_data();
        close_context_menu();
        pending_return_to_base = true;
        close(current_screen);
        return;
    }
    else
    {
        std::cout << "Cannot use this item" << std::endl;
        show_feedback("Cannot use this item", vec3(1.f, 0.45f, 0.45f));
    }

    close_context_menu();
}

void BackpackSystem::execute_drop()
{
    if (context_slot < 0)
    {
        cancel_hold();
        return;
    }
    if (!has_cached_player)
    {
        cancel_hold();
        return;
    }
    if (!registry.inventory.has(cached_player))
    {
        cancel_hold();
        return;
    }

    int item_idx = slot_to_item_index[context_slot];
    if (item_idx < 0)
    {
        cancel_hold();
        return;
    }

    Inventory &inv = registry.inventory.get(cached_player);
    if (item_idx >= (int)inv.items.size())
    {
        cancel_hold();
        return;
    }

    Item &item = inv.items[item_idx];
    if (item.quantity <= 0)
    {
        cancel_hold();
        return;
    }

    const ItemDefinition &def = get_item_definition(item.id);
    int drop_qty = (hold_action == DropAction::Drop1) ? 1 : item.quantity;
    drop_qty = std::min(drop_qty, item.quantity);
    item.quantity -= drop_qty;

    std::string feedback = "Dropped " + std::to_string(drop_qty) + " " + std::string(def.name);

    if (item.quantity <= 0)
    {
        inv.items.erase(inv.items.begin() + item_idx);
    }

    std::cout << feedback << std::endl;
    show_feedback(feedback);

    sync_data();

    bool slot_gone = (slot_to_item_index[context_slot] < 0);
    if (slot_gone)
    {
        selected_slot = -1;
        cancel_hold();
        close_context_menu();
    }
    else
    {
        cancel_hold();
    }
}

void BackpackSystem::open_inspect_modal(ItemId id)
{
    if (!is_valid_item_id(id))
    {
        close_context_menu();
        return;
    }

    if (registry.uiComponents.has(highlight_entity))
    {
        registry.uiComponents.get(highlight_entity).visible = false;
    }
    inspect_overlay_ui.open(id, current_screen, 10, 20, 21, 18.f);
}

void BackpackSystem::close_inspect_modal()
{
    inspect_overlay_ui.close();
    sync_data();
}

bool BackpackSystem::is_inside_inspect_panel(vec2 mouse) const
{
    return inspect_overlay_ui.contains(mouse);
}

bool BackpackSystem::is_inside_context_menu(vec2 mouse) const
{
    if (!context_menu_open)
    {
        return false;
    }

    const float menu_h = context_btn_h * 4.f + 12.f;
    return mouse.x >= context_menu_x &&
           mouse.x <= context_menu_x + context_btn_w &&
           mouse.y >= context_menu_y &&
           mouse.y <= context_menu_y + menu_h;
}

void BackpackSystem::step(float elapsed_ms, Entity player)
{
    if (!ui_created)
        return;

    if (registry.inventory.has(player))
    {
        cached_player = player;
        has_cached_player = true;
    }

    if (hold_active)
    {
        hold_elapsed_ms += elapsed_ms;
        float progress = std::min(hold_elapsed_ms / hold_required_ms, 1.f);

        Entity fill = (hold_action == DropAction::Drop1) ? context_fill_one : context_fill_all;
        if (registry.motions.has(fill))
        {
            float fill_w = context_btn_w * progress;
            registry.motions.get(fill).scale.x = fill_w;
            float base_x = context_menu_x + fill_w / 2.f;
            registry.motions.get(fill).position.x = base_x;
        }

        if (progress >= 1.f)
        {
            execute_drop();
        }
    }

    if (selected_slot >= 0 && registry.uiComponents.has(selection_entity))
    {
        int row = selected_slot / GRID_COLS;
        int col = selected_slot % GRID_COLS;
        float cx = grid_left + col * (cell_size + cell_pad) + cell_size / 2.f;
        float cy = grid_top + row * (cell_size + cell_pad) + cell_size / 2.f;
        if (registry.motions.has(selection_entity))
        {
            registry.motions.get(selection_entity).position = vec2(cx, cy);
        }
        registry.uiComponents.get(selection_entity).visible = true;
    }
    else if (registry.uiComponents.has(selection_entity))
    {
        registry.uiComponents.get(selection_entity).visible = false;
    }

    if (feedback_timer_ms > 0.f)
    {
        feedback_timer_ms -= elapsed_ms;
        if (feedback_timer_ms <= 0.f)
        {
            feedback_timer_ms = 0.f;
            if (registry.uiComponents.has(feedback_text))
            {
                registry.uiComponents.get(feedback_text).visible = false;
            }
            if (registry.uiTexts.has(feedback_text))
            {
                registry.uiTexts.get(feedback_text).text = "";
            }
        }
    }

    sync_data();
}

void BackpackSystem::reset_interaction()
{
    close_inspect_modal();
    close_context_menu();
    cancel_hold();
    selected_slot = -1;
    hovered_slot = -1;
    feedback_timer_ms = 0.f;
    if (registry.uiComponents.has(feedback_text))
    {
        registry.uiComponents.get(feedback_text).visible = false;
    }
    if (registry.uiComponents.has(selection_entity))
    {
        registry.uiComponents.get(selection_entity).visible = false;
    }
    if (registry.uiComponents.has(highlight_entity))
    {
        registry.uiComponents.get(highlight_entity).visible = false;
    }
}

bool BackpackSystem::on_mouse_move(vec2 mouse)
{
    if (!ui_created)
        return true;

    if (inspect_overlay_ui.is_open())
    {
        inspect_overlay_ui.on_mouse_move(mouse);
        return true;
    }

    const bool mouse_over_menu = is_inside_context_menu(mouse);
    hovered_slot = mouse_over_menu ? -1 : selectable_grid_slot_at(mouse);
    const int hovered_passive_slot = mouse_over_menu ? -1 : selectable_passive_skill_slot_at(mouse);

    if (registry.uiComponents.has(highlight_entity))
    {
        if (hovered_passive_slot >= 0 && registry.motions.has(passive_skill_slots[hovered_passive_slot].cell_bg))
        {
            registry.motions.get(highlight_entity).position =
                registry.motions.get(passive_skill_slots[hovered_passive_slot].cell_bg).position;
            registry.uiComponents.get(highlight_entity).visible = true;
        }
        else if (hovered_slot >= 0)
        {
            int row = hovered_slot / GRID_COLS;
            int col = hovered_slot % GRID_COLS;
            float cx = grid_left + col * (cell_size + cell_pad) + cell_size / 2.f;
            float cy = grid_top + row * (cell_size + cell_pad) + cell_size / 2.f;
            if (registry.motions.has(highlight_entity))
            {
                registry.motions.get(highlight_entity).position = vec2(cx, cy);
            }
            registry.uiComponents.get(highlight_entity).visible = true;
        }
        else
        {
            registry.uiComponents.get(highlight_entity).visible = false;
        }
    }

    if (context_menu_open)
    {
        BackpackContextAction old_ctx = context_hovered;
        context_hovered = selectable_context_action_at(mouse);
        if (context_hovered != old_ctx)
        {
            vec3 normal_color(0.1f, 0.1f, 0.1f);
            vec3 hover_color(0.8f, 0.2f, 0.2f);
            if (registry.uiTexts.has(context_use))
                registry.uiTexts.get(context_use).color =
                    (context_hovered == BackpackContextAction::Use) ? hover_color : normal_color;
            if (registry.uiTexts.has(context_inspect))
                registry.uiTexts.get(context_inspect).color =
                    (context_hovered == BackpackContextAction::Inspect) ? hover_color : normal_color;
            if (registry.uiTexts.has(context_drop_one))
                registry.uiTexts.get(context_drop_one).color =
                    (context_hovered == BackpackContextAction::DropOne) ? hover_color : normal_color;
            if (registry.uiTexts.has(context_drop_all))
                registry.uiTexts.get(context_drop_all).color =
                    (context_hovered == BackpackContextAction::DropAll) ? hover_color : normal_color;
        }

        if (hold_active)
        {
            const BackpackContextAction expected =
                (hold_action == DropAction::Drop1)
                ? BackpackContextAction::DropOne
                : BackpackContextAction::DropAll;
            if (context_hovered != expected)
            {
                cancel_hold();
            }
        }
    }

    const bool hovered_item_slot = hovered_slot >= 0 && slot_to_item_index[hovered_slot] >= 0;
    if (!mouse_over_menu && hovered_item_slot)
    {
        if (!context_menu_open || context_slot != hovered_slot || mouse_over_menu)
        {
            int row = hovered_slot / GRID_COLS;
            int col = hovered_slot % GRID_COLS;
            float cell_right = grid_left + col * (cell_size + cell_pad) + cell_size;
            float cell_top = grid_top + row * (cell_size + cell_pad);
            open_context_menu(hovered_slot, vec2(cell_right - 4.f, cell_top + 20.f));
            context_hovered = selectable_context_action_at(mouse);
        }
    }
    else if (!mouse_over_menu && !hold_active && context_menu_open)
    {
        close_context_menu();
    }

    return true;
}

bool BackpackSystem::on_mouse_button(int button, int action, vec2 mouse)
{
    if (!ui_created)
        return true;

    if (inspect_overlay_ui.is_open())
    {
        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
        {
            close_inspect_modal();
            return true;
        }

        if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
        {
            if (inspect_overlay_ui.contains_back_button(mouse))
            {
                close_inspect_modal();
            }
            return true;
        }

        return true;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            if (context_menu_open)
            {
                const BackpackContextAction context_action = selectable_context_action_at(mouse);
                if (context_action == BackpackContextAction::Use)
                {
                    execute_use();
                    return true;
                }
                else if (context_action == BackpackContextAction::Inspect)
                {
                    if (context_slot >= 0 && has_cached_player && registry.inventory.has(cached_player))
                    {
                        const int item_idx = slot_to_item_index[context_slot];
                        Inventory& inv = registry.inventory.get(cached_player);
                        if (item_idx >= 0 && item_idx < (int)inv.items.size())
                        {
                            open_inspect_modal(inv.items[item_idx].id);
                            return true;
                        }
                    }
                    close_context_menu();
                    return true;
                }
                else if (context_action == BackpackContextAction::DropOne)
                {
                    start_hold(DropAction::Drop1);
                    return true;
                }
                else if (context_action == BackpackContextAction::DropAll)
                {
                    start_hold(DropAction::DropAll);
                    return true;
                }
                else
                {
                    close_context_menu();
                }
            }

            const int passive_slot = selectable_passive_skill_slot_at(mouse);
            if (passive_slot >= 0 &&
                has_cached_player &&
                registry.skillItemInventories.has(cached_player))
            {
                const SkillItemInventory& inv = registry.skillItemInventories.get(cached_player);
                if (inv.slots[passive_slot].occupied)
                {
                    open_inspect_modal(inv.slots[passive_slot].item_id);
                    return true;
                }
            }

            int slot = selectable_grid_slot_at(mouse);
            if (slot >= 0)
            {
                selected_slot = (selected_slot == slot) ? -1 : slot;
            }
            else
            {
                selected_slot = -1;
            }
        }
        else if (action == GLFW_RELEASE)
        {
            if (hold_active)
            {
                cancel_hold();
            }
        }
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
    {
        const int passive_slot = selectable_passive_skill_slot_at(mouse);
        if (passive_slot >= 0 &&
            has_cached_player &&
            registry.skillItemInventories.has(cached_player))
        {
            const SkillItemInventory& inv = registry.skillItemInventories.get(cached_player);
            if (inv.slots[passive_slot].occupied)
            {
                open_inspect_modal(inv.slots[passive_slot].item_id);
                return true;
            }
        }

        int slot = selectable_grid_slot_at(mouse);
        if (slot >= 0)
        {
            if (slot_to_item_index[slot] >= 0)
            {
                selected_slot = slot;
            }
        }
    }

    return true;
}
