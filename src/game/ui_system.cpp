#include "game/ui_system.hpp"
#include "game/registry.hpp"
#include "game/save_system.hpp"

#include "engine/common/player.hpp"
#include "engine/render/render_system.hpp"

#include <iostream>
#include <algorithm>
#include <cmath>
#include <limits>


void UISystem::init(RenderSystem *renderer_arg) {
    this->renderer = renderer_arg;
}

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

static int get_price_or_minus1(const std::unordered_map<ItemId, int> & mp, ItemId id) {
    auto it = mp.find(id);
    if (it == mp.end()) return -1;
    return it->second;
}

static bool point_in_rect(vec2 point, vec2 center, vec2 size) {
    const float half_w = std::abs(size.x) * 0.5f;
    const float half_h = std::abs(size.y) * 0.5f;
    return point.x >= center.x - half_w &&
           point.x <= center.x + half_w &&
           point.y >= center.y - half_h &&
           point.y <= center.y + half_h;
}

static int count_visible_items(const Inventory* inv) {
    if (inv == nullptr) {
        return 0;
    }

    int count = 0;
    for (const auto& item : inv->items) {
        if (is_valid_item_id(item.id) && item.quantity > 0) {
            ++count;
        }
    }
    return count;
}

static ItemId visible_item_id_at(const Inventory* inv, int visible_slot) {
    if (inv == nullptr || visible_slot < 0) {
        return ItemId::ITEM_COUNT;
    }

    int current_visible = 0;
    for (const auto& item : inv->items) {
        if (!is_valid_item_id(item.id) || item.quantity <= 0) continue;
        if (current_visible == visible_slot) {
            return item.id;
        }
        ++current_visible;
    }

    return ItemId::ITEM_COUNT;
}

static vec2 get_hover_menu_center(vec2 anchor_center, vec2 menu_size, bool is_skill_menu) {
    constexpr vec2 regular_offset = vec2(42.f, 24.f);
    constexpr vec2 skill_offset = vec2(32.f, 24.f);
    constexpr float screen_margin = 10.f;

    vec2 center = anchor_center + (is_skill_menu ? skill_offset : regular_offset);
    center.x = std::clamp(center.x,
                          menu_size.x * 0.5f + screen_margin,
                          WINDOW_WIDTH_PX - menu_size.x * 0.5f - screen_margin);
    center.y = std::clamp(center.y,
                          menu_size.y * 0.5f + screen_margin,
                          WINDOW_HEIGHT_PX - menu_size.y * 0.5f - screen_margin);
    return center;
}

void UISystem::rebuild_base_center_message() {
    if (registry.uiComponents.has(base_center_message_entity)) {
        registry.remove_all_components_of(base_center_message_entity);
    }
    base_center_message_entity = Entity();

    if (base_center_message.empty() ||
        base_center_message_timer_ms <= 0.f ||
        base_state.mode != BaseScreenMode::WorldCharacterOverlay) {
        return;
    }

    const float w = static_cast<float>(WINDOW_WIDTH_PX);
    const float h = static_cast<float>(WINDOW_HEIGHT_PX);
    const float scale = 0.34f;

    base_center_message_entity = Entity();
    Motion& motion = registry.motions.emplace(base_center_message_entity);
    motion.position = vec2(w * 0.52f, h * 0.845f);

    UIComponent& ui = registry.uiComponents.emplace(base_center_message_entity);
    ui.screen_id = GAME_SCREEN_ID::BASE_SCREEN;
    ui.z_index = 6;

    UIText& text = registry.uiTexts.emplace(base_center_message_entity);
    text.text = base_center_message;
    text.color = vec3(1.f, 0.78f, 0.35f);
    text.scale = scale;
}

void UISystem::show_base_center_message(const std::string& text, float duration_ms) {
    base_center_message = text;
    base_center_message_timer_ms = std::max(0.f, duration_ms);
    rebuild_base_center_message();
}

void UISystem::clear_base_center_message() {
    base_center_message.clear();
    base_center_message_timer_ms = 0.f;
    if (registry.uiComponents.has(base_center_message_entity)) {
        registry.remove_all_components_of(base_center_message_entity);
    }
    base_center_message_entity = Entity();
}

void UISystem::step(float elapsed_ms, GAME_SCREEN_ID current_screen) {
    if (current_screen == GAME_SCREEN_ID::BASE_SCREEN && base_center_message_timer_ms > 0.f) {
        base_center_message_timer_ms = std::max(0.f, base_center_message_timer_ms - elapsed_ms);
        if (base_center_message_timer_ms <= 0.f) {
            clear_base_center_message();
        }
    }

    if (current_screen == GAME_SCREEN_ID::START_SCREEN ||
        current_screen == GAME_SCREEN_ID::LOAD_SCREEN ||
        current_screen == GAME_SCREEN_ID::BASE_SCREEN ||
        current_screen == GAME_SCREEN_ID::PLAYING_SCREEN) {
        const std::vector<Entity> button_entities = registry.uiTextButtons.entities;

        for (Entity e: button_entities) {
            if (!registry.uiTextButtons.has(e)) continue;
            UITextButton &b = registry.uiTextButtons.get(e);
            if (b.label.empty()) continue;

            const bool disabled_deploy_button =
                current_screen == GAME_SCREEN_ID::BASE_SCREEN &&
                base_state.mode == BaseScreenMode::WorldCharacterOverlay &&
                !base_state.deploy_enabled &&
                b.button_index == 900;
            if (disabled_deploy_button) {
                b.color = vec3(0.45f, 0.45f, 0.45f);
                b.scale = 0.5f;
                continue;
            }

            const bool compact_context_button =
                (b.button_index >= 600 && b.button_index <= 606) ||
                (b.button_index >= 760 && b.button_index <= 765);
            if (compact_context_button) {
                b.scale = 0.24f;
                if (b.is_hovered) {
                    b.color = vec3(0.8f, 0.2f, 0.2f); //red
                } else {
                    b.color = vec3(0.1f, 0.1f, 0.1f); //black
                }
                continue;
            }
            if (b.is_hovered) {
                b.color = vec3(1.0f, 0.85f, 0.3f); //yellow
                b.scale = 0.55f;
            } else {
                b.color = vec3(0.8f, 0.8f, 0.8f); //grey
                b.scale = 0.5f;
            }

        }

        if (current_screen == GAME_SCREEN_ID::BASE_SCREEN &&
            base_state.mode != BaseScreenMode::Hidden) {
            for (Entity e : button_entities) {
                if (!registry.uiTextButtons.has(e) ||
                    !registry.uiComponents.has(e) ||
                    !registry.renderRequests.has(e)) continue;
                UIComponent& ui = registry.uiComponents.get(e);
                if (!ui.visible || ui.screen_id != GAME_SCREEN_ID::BASE_SCREEN) continue;

                UITextButton& b = registry.uiTextButtons.get(e);
                const int idx = b.button_index;

                if (base_state.tab == BaseTab::Loadout) {
                    const bool skill_cell = (idx >= 500 && idx <= 502);
                    const bool stash_cell = (idx >= 510 && idx <= 529);
                    const bool backpack_cell = (idx >= 550 && idx <= 569);
                    if (!skill_cell && !stash_cell && !backpack_cell) continue;

                    if (skill_cell) {
                        registry.renderRequests.get(e).used_texture =
                            b.is_hovered ? TEXTURE_ASSET_ID::UI_HIGHLIGHT : TEXTURE_ASSET_ID::UI_GRAY;
                        continue;
                    }

                    const bool is_stash = stash_cell;
                    const int slot = is_stash ? (idx - 510) : (idx - 550);
                    const bool selected = (base_state.selected_slot == slot) &&
                                          (base_state.selected_is_stash == is_stash);

                    TEXTURE_ASSET_ID tex = TEXTURE_ASSET_ID::UI_GRAY;
                    if (selected) {
                        tex = TEXTURE_ASSET_ID::UI_RED;
                    } else if (b.is_hovered) {
                        tex = TEXTURE_ASSET_ID::UI_HIGHLIGHT;
                    }
                    registry.renderRequests.get(e).used_texture = tex;
                } else if (base_state.tab == BaseTab::Shop) {
                    const bool shop_cell = (idx >= 700 && idx <= 719);
                    const bool stash_cell = (idx >= 720 && idx <= 739);
                    if (!shop_cell && !stash_cell) continue;

                    const bool is_stash = stash_cell;
                    const int slot = is_stash ? (idx - 720) : (idx - 700);
                    const bool selected = (base_state.selected_slot == slot) &&
                                          (base_state.selected_is_stash == is_stash);

                    TEXTURE_ASSET_ID tex = TEXTURE_ASSET_ID::UI_GRAY;
                    if (selected) {
                        tex = TEXTURE_ASSET_ID::UI_RED;
                    } else if (b.is_hovered) {
                        tex = TEXTURE_ASSET_ID::UI_HIGHLIGHT;
                    }
                    registry.renderRequests.get(e).used_texture = tex;
                }
            }
        }
        // if (current_screen == GAME_SCREEN_ID::LOAD_SCREEN) {
        //     for (int i = 0; i < 3; i++) {
        //         if (registry.uiComponents.has(slot_highlights[i])) {
        //             //in mouse move
        //         }
        //     }
        // }
    }
}


void UISystem::on_mouse_move(vec2 mouse_pos, GAME_SCREEN_ID current_screen) {
    if (current_screen == GAME_SCREEN_ID::START_SCREEN ||
        current_screen == GAME_SCREEN_ID::LOAD_SCREEN ||
        current_screen == GAME_SCREEN_ID::BASE_SCREEN ||
        current_screen == GAME_SCREEN_ID::PLAYING_SCREEN) {
        const std::vector<Entity> button_entities = registry.uiTextButtons.entities;
        for (Entity e: button_entities) {
            if (!registry.uiTextButtons.has(e)) continue;
            UITextButton &b = registry.uiTextButtons.get(e);
            if (!registry.uiComponents.has(e) ||
                !registry.uiComponents.get(e).visible)
                continue;
            if (!registry.motions.has(e)) continue;

            // skip Back button hover when overwrite dialog is showing
            if (overwrite_showing && b.button_index == 20) {
                b.is_hovered = false;
                continue;
            }

            Motion& m = registry.motions.get(e);

            float half_w = std::abs(m.scale.x) / 2.f;
            float half_h = std::abs(m.scale.y) / 2.f;
            b.is_hovered = (mouse_pos.x >= m.position.x - half_w &&
                            mouse_pos.x <= m.position.x + half_w &&
                            mouse_pos.y >= m.position.y - half_h &&
                            mouse_pos.y <= m.position.y + half_h);
        }

        if (current_screen == GAME_SCREEN_ID::BASE_SCREEN && base_inspect_overlay.is_open()) {
            base_inspect_overlay.on_mouse_move(mouse_pos);
        }
    }

    //slot hover
    if (current_screen == GAME_SCREEN_ID::LOAD_SCREEN) {
        for (int i = 0; i < 3; i++) {
            if (!registry.uiComponents.has(slot_highlights[i])) continue;
            if (!slot_has_data[i] || overwrite_showing) {
                registry.uiComponents.get(slot_highlights[i]).visible = false;
                continue;
            }

            float cy = ls_card_start_y + i * ls_card_spacing;
            float half_w = ls_card_w / 2.f;
            float half_h = ls_card_h / 2.f;
            bool hovered = (mouse_pos.x >= ls_card_x - half_w &&
                            mouse_pos.x <= ls_card_x + half_w &&
                            mouse_pos.y >= cy - half_h &&
                            mouse_pos.y <= cy + half_h);
            registry.uiComponents.get(slot_highlights[i]).visible = hovered;
        }
    }
}


bool UISystem::on_mouse_button(int button, int action, 
    vec2 mouse_pos, GAME_SCREEN_ID current_screen, int& out_clicked_button,
    bool& out_is_right_click) {


    out_clicked_button = -1;
    out_is_right_click = false;

    if (current_screen == GAME_SCREEN_ID::START_SCREEN ||
        current_screen == GAME_SCREEN_ID::LOAD_SCREEN ||
        current_screen == GAME_SCREEN_ID::BASE_SCREEN ||
        current_screen == GAME_SCREEN_ID::PLAYING_SCREEN) {

        bool is_left  = (button == GLFW_MOUSE_BUTTON_LEFT);
        bool is_right = (button == GLFW_MOUSE_BUTTON_RIGHT);

        if ((is_left || is_right) && action == GLFW_PRESS) {
            Entity best = Entity();
            bool found = false;
            int best_z = std::numeric_limits<int>::min();
            const std::vector<Entity> button_entities = registry.uiTextButtons.entities;
            for (Entity e : button_entities) {
                if (!registry.uiTextButtons.has(e) ||
                    !registry.uiComponents.has(e) ||
                    !registry.motions.has(e)) continue;
                UIComponent& ui = registry.uiComponents.get(e);
                if (!ui.visible || ui.screen_id != current_screen) continue;

                Motion& m = registry.motions.get(e);
                float half_w = std::abs(m.scale.x) / 2.f;
                float half_h = std::abs(m.scale.y) / 2.f;
                bool hit = (mouse_pos.x >= m.position.x - half_w &&
                            mouse_pos.x <= m.position.x + half_w &&
                            mouse_pos.y >= m.position.y - half_h &&
                            mouse_pos.y <= m.position.y + half_h);
                if (!hit) continue;
                if (!found || ui.z_index > best_z) {
                    found = true;
                    best = e;
                    best_z = ui.z_index;
                }
            }
            if (found) {
                if (!registry.uiTextButtons.has(best)) {
                    return false;
                }
                out_clicked_button = registry.uiTextButtons.get(best).button_index;
                out_is_right_click = is_right;
                return true;
            }
            return false;
        }

        return false;
    }

    return false;
}


void UISystem::switch_screen_ui(GAME_SCREEN_ID old_screen, GAME_SCREEN_ID new_screen) {
    if (old_screen == GAME_SCREEN_ID::BASE_SCREEN) {
        base_inspect_overlay.close();
        base_inspect_overlay.invalidate();
        clear_base_center_message();
    }

    destroy_screen_entities(old_screen);

    switch (new_screen) {
        case GAME_SCREEN_ID::START_SCREEN:
            create_start_screen();
            break;
        case GAME_SCREEN_ID::LOAD_SCREEN:
            // called in worldsystem
            break;
        case GAME_SCREEN_ID::BASE_SCREEN:
            // create_base_screen called by WorldSystem
            break;
        case GAME_SCREEN_ID::PLAYING_SCREEN:
            break;
        default:
            break;
    }
}


void UISystem::destroy_screen_entities(GAME_SCREEN_ID screen) {
    std::vector<Entity> to_remove;
    
    const std::vector<Entity> ui_entities = registry.uiComponents.entities;
    for (Entity e : ui_entities) {
        if (!registry.uiComponents.has(e)) continue;
        const UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id != screen) {
            continue;
        }
        to_remove.push_back(e);
    }

    for (Entity e : to_remove) {
        registry.remove_all_components_of(e);
    }
}

//start screen
void UISystem::create_start_screen() {

    float w = static_cast<float>(WINDOW_WIDTH_PX);
    float h = static_cast<float>(WINDOW_HEIGHT_PX);

    {
        Entity bg = Entity();
        Motion& m = registry.motions.emplace(bg);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w, h);
        registry.renderRequests.insert(bg, {
            TEXTURE_ASSET_ID::UI_START_BG,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(bg);
        ui.screen_id = GAME_SCREEN_ID::START_SCREEN;
        ui.z_index = 0;
    }

    {
        Entity title = Entity();
        Motion& m = registry.motions.emplace(title);

        m.position = vec2(w * 0.5f, h * 0.22f);

        m.scale = vec2(650.f, 276.f);

        registry.renderRequests.insert(title, {
            TEXTURE_ASSET_ID::UI_TITLE,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });

        UIComponent& ui = registry.uiComponents.emplace(title);
        ui.screen_id = GAME_SCREEN_ID::START_SCREEN;
        ui.z_index = 1;
    }

    auto make_option = [&](const std::string& label, int index, vec2 pos) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = vec2(300.f, 40.f);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::START_SCREEN;
        ui.z_index = 2;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = index;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.5f;
    };

    float spacing = 50.f;

    make_option("New Game   ", 0, vec2(w * 0.53f, h * 0.5f));
    make_option("Load Game  ", 1, vec2(w * 0.53f, h * 0.5f + spacing * 1));
    make_option("Tutorial   ", 2, vec2(w * 0.53f, h * 0.5f + spacing* 2));
    make_option("Quit       ", 3, vec2(w * 0.53f, h * 0.5f + spacing* 3));
}


//load screen
void UISystem::create_load_screen(LoadScreenMode mode) {

    float w = static_cast<float>(WINDOW_WIDTH_PX);
    float h = static_cast<float>(WINDOW_HEIGHT_PX);

    //bg
    {
        Entity bg = Entity();
        Motion& m = registry.motions.emplace(bg);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w, h);
        registry.renderRequests.insert(bg, {
            TEXTURE_ASSET_ID::UI_START_BG,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(bg);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 0;
    }

    // new/load
    {
        Entity title = Entity();
        Motion& m = registry.motions.emplace(title);
        m.position = vec2(w * 0.15f, h * 0.1f);
        UIComponent& ui = registry.uiComponents.emplace(title);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 1;
        UIText& t = registry.uiTexts.emplace(title);
        t.text = (mode == LoadScreenMode::NewGame) ? "NEW GAME" : "LOAD GAME";
        t.color = vec3(0.85f, 0.65f, 0.4f);
        t.scale = 0.7f;
    }

    //3 slots
    float card_x = w * 0.5f;
    float card_start_y = h * 0.28f;
    float card_spacing = h * 0.22f;
    float card_w = w * 0.7f;
    float card_h = h * 0.16f;

    ls_card_x = card_x;
    ls_card_w = card_w;
    ls_card_h = card_h;
    ls_card_start_y = card_start_y;
    ls_card_spacing = card_spacing;

    for (int slot = 1; slot <= 3; slot++) {
        float cy = card_start_y + (slot - 1) * card_spacing;
        bool exists = SaveSystem::slot_exists(slot);
        int gold = exists ? SaveSystem::slot_gold(slot) : 0;
        slot_has_data[slot - 1] = exists;

        {
            Entity card = Entity();
            Motion& m = registry.motions.emplace(card);
            m.position = vec2(card_x, cy);
            m.scale = vec2(card_w, card_h);
            registry.renderRequests.insert(card, {
                TEXTURE_ASSET_ID::UI_GRAY,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& ui = registry.uiComponents.emplace(card);
            ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
            ui.z_index = 1;
        }

        {
            Entity hl = Entity();
            Motion& m = registry.motions.emplace(hl);
            m.position = vec2(card_x, cy);
            m.scale = vec2(card_w + 6.f, card_h + 6.f);
            registry.renderRequests.insert(hl, {
                TEXTURE_ASSET_ID::UI_HIGHLIGHT,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& ui = registry.uiComponents.emplace(hl);
            ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
            ui.z_index = 0;
            ui.visible = false;
            slot_highlights[slot - 1] = hl;
        }

        //card
        {
            Entity btn = Entity();
            Motion& m = registry.motions.emplace(btn);
            m.position = vec2(card_x, cy);
            m.scale = vec2(card_w, card_h);
            UIComponent& ui = registry.uiComponents.emplace(btn);
            ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
            ui.z_index = 2;
            UITextButton& opt = registry.uiTextButtons.emplace(btn);
            opt.label = "";
            opt.button_index = 10 + slot;
            opt.is_hovered = false;
            opt.color = vec3(0.f);
            opt.scale = 0.001f;
        }

        //slot name
        {
            Entity lbl = Entity();
            Motion& m = registry.motions.emplace(lbl);
            m.position = vec2(card_x - card_w * 0.35f, cy - card_h * 0.15f);
            UIComponent& ui = registry.uiComponents.emplace(lbl);
            ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
            ui.z_index = 3;
            UIText& t = registry.uiTexts.emplace(lbl);
            t.text = "Save " + std::to_string(slot);
            t.color = vec3(1.f);
            t.scale = 0.45f;
        }

        //slot info
        {
            Entity status = Entity();
            Motion& m = registry.motions.emplace(status);
            m.position = vec2(card_x - card_w * 0.35f, cy + card_h * 0.2f);
            UIComponent& ui = registry.uiComponents.emplace(status);
            ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
            ui.z_index = 3;
            UIText& t = registry.uiTexts.emplace(status);
            if (exists) {
                t.text = "Gold: " + std::to_string(gold);
                t.color = vec3(0.9f, 0.8f, 0.3f);
            } else {
                t.text = "NO DATA";
                t.color = vec3(0.5f, 0.5f, 0.5f);
            }
            t.scale = 0.35f;
        }
    }

    //back
    {
        Entity back = Entity();
        Motion& m = registry.motions.emplace(back);
        m.position = vec2(w * 0.5f, h * 0.92f);
        m.scale = vec2(200.f, 40.f);
        UIComponent& ui = registry.uiComponents.emplace(back);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 2;
        UITextButton& opt = registry.uiTextButtons.emplace(back);
        opt.label = "Back";
        opt.button_index = 20;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.5f;
    }

    //overwrite background
    {
        Entity bg = Entity();
        Motion& m = registry.motions.emplace(bg);
        m.position = vec2(w * 0.5f, h * 0.46f);
        m.scale = vec2(w * 0.30f, h * 0.2f);
        registry.renderRequests.insert(bg, {
            TEXTURE_ASSET_ID::UI_WHITE,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(bg);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 5;
        ui.visible = false;
    }

    {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = vec2(w * 0.38f, h * 0.42f);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 5;
        ui.visible = false;
        UIText& t = registry.uiTexts.emplace(e);
        t.text = "Overwrite this save?";
        t.color = vec3(1.f, 0.4f, 0.4f);
        t.scale = 0.5f;
    }

    {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = vec2(w * 0.4f, h * 0.50f);
        m.scale = vec2(150.f, 40.f);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 5;
        ui.visible = false;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = "Yes";
        opt.button_index = 30;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.5f;
    }

    {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = vec2(w * 0.59f, h * 0.50f);
        m.scale = vec2(150.f, 40.f);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = GAME_SCREEN_ID::LOAD_SCREEN;
        ui.z_index = 5;
        ui.visible = false;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = "No";
        opt.button_index = 31;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.5f;
    }
}

void UISystem::show_overwrite_confirm(int slot_id) {
    overwrite_showing = true;
    const std::vector<Entity> ui_entities = registry.uiComponents.entities;
    for (Entity e : ui_entities) {
        if (!registry.uiComponents.has(e)) continue;
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id == GAME_SCREEN_ID::LOAD_SCREEN && ui.z_index == 5) {
            ui.visible = true;
        }
    }
    for (Entity e : registry.uiTexts.entities) {
        if (!registry.uiComponents.has(e)) continue;
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id == GAME_SCREEN_ID::LOAD_SCREEN && ui.z_index == 5) {
            UIText& t = registry.uiTexts.get(e);
            if (t.text.find("Overwrite") != std::string::npos || t.text.find("Save") != std::string::npos) {
                t.text = "Overwrite Save " + std::to_string(slot_id) + "?";
            }
        }
    }
}

void UISystem::show_confirm_dialog(GAME_SCREEN_ID screen,
                         const std::string& message,
                         int yes_button_id,
                         int no_button_id) 
{
    hide_confirm_dialog();

    confirm_visible = true;
    confirm_screen = screen;

    // if the confirm diaglog is display, the make the ui text disappear
    confirm_hidden_entities.clear();
    const std::vector<Entity> ui_entities = registry.uiComponents.entities;
    for (Entity e : ui_entities) 
    {
        if (!registry.uiComponents.has(e)) 
            continue;
        if (!registry.uiTextButtons.has(e)) 
            continue;

        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id == screen && ui.visible) 
        {
            confirm_hidden_entities.push_back(e);
            ui.visible = false;
        }
    }

    const float w = static_cast<float>(WINDOW_WIDTH_PX);
    const float h = static_cast<float>(WINDOW_HEIGHT_PX);
    const int dialog_z = 30;

    auto track_entity = [&](Entity e) 
    {
        confirm_dialog_entities.push_back(e);
    };

    auto make_panel_sprite = [&](vec2 pos, vec2 scale, TEXTURE_ASSET_ID tex, int z) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = scale;
        registry.renderRequests.insert(e, {
            tex,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = screen;
        ui.z_index = z;
        track_entity(e);
        return e;
    };

    auto make_button = [&](const std::string& label, int id, vec2 pos) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = vec2(120.f, 35.f);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = screen;
        ui.z_index = dialog_z + 3;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = id;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.45f;
        track_entity(e);
    };

    std::vector<std::string> lines;
    if (message.size() > 34) {
        size_t split = message.rfind(' ', 34);
        if (split == std::string::npos || split < 16) {
            split = message.find(' ', 34);
        }
        if (split != std::string::npos) {
            lines.push_back(message.substr(0, split));
            lines.push_back(message.substr(split + 1));
        } else {
            lines.push_back(message);
        }
    } else {
        lines.push_back(message);
    }

    make_panel_sprite(vec2(w * 0.5f, h * 0.5f), vec2(w, h), TEXTURE_ASSET_ID::UI_PANEL_DARK, dialog_z);
    make_panel_sprite(vec2(w * 0.5f, h * 0.46f), vec2(w * 0.46f + 8.f, h * 0.24f + 8.f), TEXTURE_ASSET_ID::UI_HIGHLIGHT, dialog_z + 1);
    make_panel_sprite(vec2(w * 0.5f, h * 0.46f), vec2(w * 0.46f, h * 0.24f), TEXTURE_ASSET_ID::UI_PANEL_DARK, dialog_z + 2);

    const float text_scale = 0.32f;
    const float first_line_y = h * 0.39f;
    const float line_gap = 30.f;

    for (int i = 0; i < (int)lines.size(); ++i) {
        Entity text_entity = Entity();
        Motion& m = registry.motions.emplace(text_entity);
        const float estimated_width = static_cast<float>(lines[i].size()) * 15.f * text_scale;
        m.position = vec2(w * 0.5f - estimated_width * 0.5f, first_line_y + i * line_gap);

        UIComponent& ui = registry.uiComponents.emplace(text_entity);
        ui.screen_id = screen;
        ui.z_index = dialog_z + 3;

        UIText& t = registry.uiTexts.emplace(text_entity);
        t.text = lines[i];
        t.color = vec3(1.f, 0.85f, 0.3f);
        t.scale = text_scale;

        track_entity(text_entity);
    }

    make_button("Yes", yes_button_id, vec2(w * 0.44f, h * 0.53f));
    make_button("No",  no_button_id,  vec2(w * 0.56f, h * 0.53f));
}

void UISystem::hide_overwrite_confirm() {
    overwrite_showing = false;
    const std::vector<Entity> ui_entities = registry.uiComponents.entities;
    for (Entity e : ui_entities) {
        if (!registry.uiComponents.has(e)) continue;
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id == GAME_SCREEN_ID::LOAD_SCREEN && ui.z_index == 5) {
            ui.visible = false;
        }
    }
}

void UISystem::hide_confirm_dialog() {
    for (Entity e : confirm_dialog_entities) {
        registry.remove_all_components_of(e);
    }
    confirm_dialog_entities.clear();

    // make the ui text appear
    for (Entity e : confirm_hidden_entities) 
    {
        if (registry.uiComponents.has(e)) 
        {
            registry.uiComponents.get(e).visible = true;
        }
    }
    confirm_hidden_entities.clear();
    
    confirm_visible = false;
    confirm_screen = GAME_SCREEN_ID::START_SCREEN;
}


static const GAME_SCREEN_ID BS = GAME_SCREEN_ID::BASE_SCREEN;

void UISystem::create_base_screen(BaseTab tab) {
    base_inspect_overlay.close();
    base_inspect_overlay.invalidate();
    destroy_screen_entities(BS);

    if (base_state.mode == BaseScreenMode::Hidden) {
        return;
    }

    float w = static_cast<float>(WINDOW_WIDTH_PX);
    float h = static_cast<float>(WINDOW_HEIGHT_PX);

    base_state.tab = tab;

    if (base_state.mode == BaseScreenMode::LegacyFullBase) {
        Entity bg = Entity();
        Motion& m = registry.motions.emplace(bg);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w, h);
        registry.renderRequests.insert(bg, {
            TEXTURE_ASSET_ID::UI_START_BG,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(bg);
        ui.screen_id = BS;
        ui.z_index = 0;
    } else {
        Entity overlay = Entity();
        Motion& m = registry.motions.emplace(overlay);
        m.position = vec2(w * 0.5f, h * 0.5f);
        m.scale = vec2(w, h);
        registry.renderRequests.insert(overlay, {
            TEXTURE_ASSET_ID::UI_BLACK_50,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(overlay);
        ui.screen_id = BS;
        ui.z_index = 0;
    }

    build_base_common(w, h);

    switch (tab) {
        case BaseTab::Character: build_character_tab(w, h); break;
        case BaseTab::Shop:      build_shop_tab(w, h); break;
        case BaseTab::Loadout:   build_loadout_tab(w, h); break;
    }

    rebuild_base_center_message();
}

void UISystem::clear_base_screen() {
    base_inspect_overlay.close();
    base_inspect_overlay.invalidate();
    clear_base_center_message();
    base_state.mode = BaseScreenMode::Hidden;
    destroy_screen_entities(BS);
}

void UISystem::create_stage_clear_screen(StageClear stageClearData) 
{
    const GAME_SCREEN_ID screen = GAME_SCREEN_ID::STAGE_CLEAR_SCREEN;
    destroy_screen_entities(screen);

    const float w = static_cast<float>(WINDOW_WIDTH_PX);
    const float h = static_cast<float>(WINDOW_HEIGHT_PX);

    auto make_text = [&](const std::string& text, vec2 pos, vec3 color, float scale, int z = 3) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = screen;
        ui.z_index = z;
        UIText& t = registry.uiTexts.emplace(e);
        t.text = text;
        t.color = color;
        t.scale = scale;
    };

    auto make_centered_text = [&](const std::string& text, float center_x, float y, vec3 color, float scale, int z = 3) {
        const float text_w = static_cast<float>(text.size()) * 15.f * scale;
        make_text(text, vec2(center_x - text_w * 0.5f, y), color, scale, z);
    };

    auto make_panel = [&](vec2 pos, vec2 scale, TEXTURE_ASSET_ID tex, int z) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = scale;
        registry.renderRequests.insert(e, {
            tex,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = screen;
        ui.z_index = z;
    };

    const int total_seconds = std::max(0, static_cast<int>(stageClearData.stage_time + 0.5f));
    const int minutes = total_seconds / 60;
    const int seconds = total_seconds % 60;

    char time_buffer[16];
    std::snprintf(time_buffer, sizeof(time_buffer), "%02d:%02d", minutes, seconds);
    const std::string time_text = time_buffer;

    const int pollution_percent = static_cast<int>(std::round(stageClearData.pollution));

    make_panel(vec2(w * 0.5f, h * 0.5f), vec2(w, h), TEXTURE_ASSET_ID::UI_START_BG, 0);
    make_panel(vec2(w * 0.5f, h * 0.5f), vec2(w, h), TEXTURE_ASSET_ID::UI_PANEL_DARK, 1);
    make_panel(vec2(w * 0.5f, h * 0.5f), vec2(w * 0.88f, h * 0.80f), TEXTURE_ASSET_ID::UI_HIGHLIGHT, 2);
    make_panel(vec2(w * 0.5f, h * 0.5f), vec2(w * 0.86f, h * 0.78f), TEXTURE_ASSET_ID::UI_PANEL_DARK, 3);

    make_centered_text("STAGE CLEAR", w * 0.72f, h * 0.16f, vec3(1.f, 0.85f, 0.3f), 0.80f, 4);

    make_centered_text(time_text, w * 0.33f, h * 0.22f, vec3(0.92f, 0.92f, 0.92f), 0.65f, 4);

    const float stats_x = w * 0.14f;
    const float stats_y = h * 0.34f;
    const float line_gap = 46.f;
    const vec3 stats_color = vec3(0.92f, 0.92f, 0.92f);

    make_text("Killed Enemy: " + std::to_string(stageClearData.killed_enemies),
              vec2(stats_x, stats_y + line_gap * 0.f), stats_color, 0.42f, 4);
    make_text("Holding Ammo: " + std::to_string(stageClearData.holding_ammo),
              vec2(stats_x, stats_y + line_gap * 1.f), stats_color, 0.42f, 4);
    make_text("Holding Money: " + std::to_string(stageClearData.holding_money),
              vec2(stats_x, stats_y + line_gap * 2.f), stats_color, 0.42f, 4);
    make_text("Holding Pill: " + std::to_string(stageClearData.holding_pill),
              vec2(stats_x, stats_y + line_gap * 3.f), stats_color, 0.42f, 4);
    make_text("Pollution: " + std::to_string(pollution_percent) + "%",
              vec2(stats_x, stats_y + line_gap * 4.f), vec3(0.95f, 0.72f, 0.42f), 0.42f, 4);


    const vec2 portrait_center = vec2(w * 0.70f, h * 0.58f);
    const vec2 portrait_size = vec2(220.f, 220.f);
    const vec2 portrait_inner_padding = vec2(18.f, 18.f);
    const vec2 portrait_outer_padding = vec2(30.f, 30.f);

    make_panel(portrait_center,
           portrait_size + portrait_outer_padding,
           TEXTURE_ASSET_ID::UI_HIGHLIGHT, 4);

    make_panel(portrait_center,
           portrait_size + portrait_inner_padding,
           TEXTURE_ASSET_ID::UI_PANEL_DARK, 5);

    {
        Entity portrait = Entity();
        Motion& m = registry.motions.emplace(portrait);
        m.position = portrait_center;
        m.scale = portrait_size;

        registry.renderRequests.insert(portrait, {
            get_character_texture(stageClearData.portrait_character, CharacterAnimState::Head, 0),
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });

        UIComponent& ui = registry.uiComponents.emplace(portrait);
        ui.screen_id = screen;
        ui.z_index = 6;
    }

    make_centered_text("Press ESC to return to base",
                       w * 0.4f, h * 0.80f,
                       vec3(0.88f, 0.88f, 0.88f), 0.30f, 4);
}

void UISystem::clear_stage_clear_screen() 
{
    destroy_screen_entities(GAME_SCREEN_ID::STAGE_CLEAR_SCREEN);
}

void UISystem::open_base_inspect(ItemId id) {
    if (!is_valid_item_id(id)) {
        return;
    }
    base_inspect_overlay.open(id, BS, std::numeric_limits<int>::min(), 6, 7, 18.f);
}

void UISystem::close_base_inspect() {
    base_inspect_overlay.close();
}

bool UISystem::handle_base_inspect_mouse(int button, int action, vec2 mouse_pos) {
    if (!base_inspect_overlay.is_open()) {
        return false;
    }

    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        close_base_inspect();
        return true;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (base_inspect_overlay.contains_back_button(mouse_pos)) {
            close_base_inspect();
        }
        return true;
    }

    return true;
}

bool UISystem::handle_base_inspect_escape() {
    if (!base_inspect_overlay.is_open()) {
        return false;
    }

    close_base_inspect();
    return true;
}

BaseHoverTarget UISystem::hit_test_base_hover(vec2 mouse_pos) const {
    BaseHoverTarget result;

    if (base_state.mode == BaseScreenMode::Hidden ||
        base_state.mode == BaseScreenMode::WorldCharacterOverlay ||
        base_state.tab == BaseTab::Character) {
        return result;
    }

    if (base_state.tab == BaseTab::Shop) {
        const int COLS = 5;
        const int ROWS = 4;
        const int TOTAL = COLS * ROWS;
        const float w = static_cast<float>(WINDOW_WIDTH_PX);
        const float h = static_cast<float>(WINDOW_HEIGHT_PX);
        const float grid_top = h * 0.24f;
        const float grid_h = h * 0.58f;
        const float shop_x0 = w * 0.14f;
        const float shop_w = w * 0.32f;
        const float cw = shop_w / COLS;
        const float ch = grid_h / ROWS;
        const float stash_x0 = w * 0.54f;
        const float stash_w = w * 0.32f;
        const float rcw = stash_w / COLS;
        const float rch = grid_h / ROWS;

        if (base_state.ctx_open && base_state.ctx_slot >= 0) {
            float ctx_cx = 0.f;
            float ctx_cy = 0.f;
            if (!base_state.ctx_is_stash) {
                ctx_cx = shop_x0 + cw * ((base_state.ctx_slot % COLS) + 0.5f) + cw * 0.5f;
                ctx_cy = grid_top + ch * ((base_state.ctx_slot / COLS) + 0.5f);
            } else {
                ctx_cx = stash_x0 + rcw * ((base_state.ctx_slot % COLS) + 0.5f) + rcw * 0.5f;
                ctx_cy = grid_top + rch * ((base_state.ctx_slot / COLS) + 0.5f);
            }

            const vec2 menu_center =
                get_hover_menu_center(vec2(ctx_cx, ctx_cy + 4.f), vec2(110.f, 82.f), false);
            if (point_in_rect(mouse_pos, menu_center, vec2(110.f, 82.f))) {
                result.over_menu = true;
                return result;
            }
        }

        std::vector<ItemId> shelf;
        if (registry.canTrade.has(base_state.hall_merchant)) {
            shelf = build_shop_shelf(registry.canTrade.get(base_state.hall_merchant));
        }
        const int stash_count = count_visible_items(base_state.stash);

        const std::vector<Entity> button_entities = registry.uiTextButtons.entities;
        for (Entity e : button_entities) {
            if (!registry.uiTextButtons.has(e) || !registry.uiComponents.has(e)) continue;
            const UIComponent& ui = registry.uiComponents.get(e);
            if (ui.screen_id != BS || !ui.visible) continue;

            const UITextButton& button = registry.uiTextButtons.get(e);
            if (!button.is_hovered) continue;

            const int idx = button.button_index;
            if (idx >= 700 && idx < 700 + TOTAL) {
                const int slot = idx - 700;
                if (slot >= 0 && slot < (int)shelf.size()) {
                    result.over_slot = true;
                    result.slot = slot;
                    result.is_stash = false;
                    return result;
                }
            } else if (idx >= 720 && idx < 720 + TOTAL) {
                const int slot = idx - 720;
                if (slot >= 0 && slot < stash_count) {
                    result.over_slot = true;
                    result.slot = slot;
                    result.is_stash = true;
                    return result;
                }
            }
        }

        return result;
    }

    if (base_state.tab == BaseTab::Loadout) {
        const int COLS = 5;
        const int ROWS = 4;
        const int TOTAL = COLS * ROWS;
        const float w = static_cast<float>(WINDOW_WIDTH_PX);
        const float h = static_cast<float>(WINDOW_HEIGHT_PX);
        const float grid_top = h * 0.24f;
        const float grid_h = h * 0.58f;
        const float stash_x0 = w * 0.28f;
        const float stash_w = w * 0.32f;
        const float cw = stash_w / COLS;
        const float ch = grid_h / ROWS;
        const float cell = std::min(cw, ch);
        const float bp_x0 = w * 0.62f;
        const float bp_w = w * 0.32f;
        const float rcw = bp_w / COLS;
        const float rch = grid_h / ROWS;
        const float skill_panel_center_x = w * 0.16f;
        const float skill_slot_gap = 14.f;
        const float skill_stack_h =
            cell * SkillItemInventory::MAX_SKILL_ITEMS +
            skill_slot_gap * (SkillItemInventory::MAX_SKILL_ITEMS - 1);
        const float skill_start_y = grid_top + std::max(0.f, (grid_h - skill_stack_h) * 0.5f);

        if (base_state.ctx_open && base_state.ctx_slot >= 0) {
            if (base_state.ctx_is_skill_slot) {
                const bool slot_has_item =
                    base_state.loadout_skill_items != nullptr &&
                    base_state.ctx_slot < SkillItemInventory::MAX_SKILL_ITEMS &&
                    base_state.loadout_skill_items->slots[base_state.ctx_slot].occupied;

                if (slot_has_item) {
                    const float ctx_cx = skill_panel_center_x + cell * 0.5f;
                    const float ctx_cy = skill_start_y + cell * 0.5f + base_state.ctx_slot * (cell + skill_slot_gap);
                    const vec2 menu_center =
                        get_hover_menu_center(vec2(ctx_cx, ctx_cy + 4.f), vec2(110.f, 58.f), false);
                    if (point_in_rect(mouse_pos, menu_center, vec2(110.f, 58.f))) {
                        result.over_menu = true;
                        return result;
                    }
                }
            } else {
                float ctx_cx = 0.f;
                float ctx_cy = 0.f;
                if (base_state.ctx_is_stash) {
                    ctx_cx = stash_x0 + cw * ((base_state.ctx_slot % COLS) + 0.5f) + cw * 0.5f;
                    ctx_cy = grid_top + ch * ((base_state.ctx_slot / COLS) + 0.5f);
                } else {
                    ctx_cx = bp_x0 + rcw * ((base_state.ctx_slot % COLS) + 0.5f) + rcw * 0.5f;
                    ctx_cy = grid_top + rch * ((base_state.ctx_slot / COLS) + 0.5f);
                }

                const ItemId ctx_item =
                    visible_item_id_at(base_state.ctx_is_stash ? base_state.stash : base_state.run_backpack,
                                       base_state.ctx_slot);
                const bool is_skill_item =
                    ctx_item != ItemId::ITEM_COUNT &&
                    get_item_definition(ctx_item).equippable_in_skill_list;
                const int row_count = is_skill_item ? 4 : 3;
                const float menu_h = 22.f * row_count + 6.f + 4.f * (row_count - 1);

                const vec2 menu_center =
                    get_hover_menu_center(vec2(ctx_cx, ctx_cy + 4.f), vec2(110.f, menu_h), false);
                if (point_in_rect(mouse_pos, menu_center, vec2(110.f, menu_h))) {
                    result.over_menu = true;
                    return result;
                }
            }
        }

        const int stash_count = count_visible_items(base_state.stash);
        const int bp_count = count_visible_items(base_state.run_backpack);

        const std::vector<Entity> button_entities = registry.uiTextButtons.entities;
        for (Entity e : button_entities) {
            if (!registry.uiTextButtons.has(e) || !registry.uiComponents.has(e)) continue;
            const UIComponent& ui = registry.uiComponents.get(e);
            if (ui.screen_id != BS || !ui.visible) continue;

            const UITextButton& button = registry.uiTextButtons.get(e);
            if (!button.is_hovered) continue;

            const int idx = button.button_index;
            if (idx >= 500 && idx <= 502) {
                const int slot = idx - 500;
                if (base_state.loadout_skill_items != nullptr &&
                    slot >= 0 &&
                    slot < SkillItemInventory::MAX_SKILL_ITEMS &&
                    base_state.loadout_skill_items->slots[slot].occupied) {
                    result.over_slot = true;
                    result.slot = slot;
                    result.is_stash = false;
                    result.is_skill_slot = true;
                    return result;
                }
            } else if (idx >= 510 && idx < 510 + TOTAL) {
                const int slot = idx - 510;
                if (slot >= 0 && slot < stash_count) {
                    result.over_slot = true;
                    result.slot = slot;
                    result.is_stash = true;
                    return result;
                }
            } else if (idx >= 550 && idx < 550 + TOTAL) {
                const int slot = idx - 550;
                if (slot >= 0 && slot < bp_count) {
                    result.over_slot = true;
                    result.slot = slot;
                    result.is_stash = false;
                    return result;
                }
            }
        }
    }

    return result;
}

void UISystem::build_base_common(float w, float h) {
    auto make_btn = [&](const std::string& label, int idx, vec2 pos, vec2 sz, int z = 2) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = idx;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.45f;
    };

    // auto make_text = [&](const std::string& text, vec2 pos, vec3 color, float scale, int z = 1) {
    //     Entity e = Entity();
    //     Motion& m = registry.motions.emplace(e);
    //     m.position = pos;
    //     UIComponent& ui = registry.uiComponents.emplace(e);
    //     ui.screen_id = BS;
    //     ui.z_index = z;
    //     UIText& t = registry.uiTexts.emplace(e);
    //     t.text = text;
    //     t.color = color;
    //     t.scale = scale;
    // };

    auto make_title = [&](const std::string& text) {
        Entity title = Entity();
        Motion& m = registry.motions.emplace(title);
        const float title_scale = 0.55f;
        const float text_w = text.size() * 15.f * title_scale;
        m.position = vec2(w * 0.50f - text_w * 0.5f, h * 0.06f);
        UIComponent& ui = registry.uiComponents.emplace(title);
        ui.screen_id = BS;
        ui.z_index = 2;
        UIText& t = registry.uiTexts.emplace(title);
        t.text = text;
        t.color = vec3(1.f, 0.85f, 0.3f);
        t.scale = title_scale;
    };

    if (base_state.mode == BaseScreenMode::LegacyFullBase) {
        float tab_y = h * 0.06f;
        vec3 active_col = {1.f, 0.85f, 0.3f};
        vec3 normal_col = {0.7f, 0.7f, 0.7f};

        const char* tab_labels[] = {"Character", "Shop", "Loadout"};
        for (int i = 0; i < 3; i++) {
            float tx = w * (0.15f + i * 0.20f);
            Entity e = Entity();
            Motion& m = registry.motions.emplace(e);
            m.position = vec2(tx, tab_y);
            m.scale = vec2(140.f, 35.f);
            UIComponent& ui = registry.uiComponents.emplace(e);
            ui.screen_id = BS;
            ui.z_index = 2;
            UITextButton& opt = registry.uiTextButtons.emplace(e);
            opt.label = tab_labels[i];
            opt.button_index = 100 + i;
            opt.is_hovered = false;
            opt.color = ((int)base_state.tab == i) ? active_col : normal_col;
            opt.scale = 0.45f;
        }
    } else if (base_state.mode == BaseScreenMode::WorldCharacterOverlay) {
        make_title("Character");
    } else if (base_state.mode == BaseScreenMode::WorldLoadoutOverlay) {
        make_title("Loadout");
    } else if (base_state.mode == BaseScreenMode::WorldShopOverlay) {
        make_title("Shop");
    }

    if (base_state.mode == BaseScreenMode::LegacyFullBase ||
        base_state.mode == BaseScreenMode::WorldCharacterOverlay) {
        const float deploy_x = (base_state.mode == BaseScreenMode::WorldCharacterOverlay)
            ? (w * 0.80f)
            : (w * 0.70f);
        make_btn("Deploy", 900, vec2(deploy_x, h * 0.94f), vec2(120.f, 35.f));
    }
    make_btn("Back",   902, vec2(w * 0.10f, h * 0.94f), vec2(100.f, 35.f));


    if (base_state.mode != BaseScreenMode::LegacyFullBase) {
        Entity panel = Entity();
        Motion& m = registry.motions.emplace(panel);
        m.position = vec2(w * 0.5f, h * 0.50f);
        m.scale = vec2(w * 0.92f, h * 0.78f);
        registry.renderRequests.insert(panel, {
            TEXTURE_ASSET_ID::UI_PANEL_DARK,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(panel);
        ui.screen_id = BS;
        ui.z_index = 1;
    }
}

void UISystem::build_character_tab(float w, float h) {
    auto& st = base_state;

    auto make_text = [&](const std::string& text, vec2 pos, vec3 color, float scale, int z = 3) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
        UIText& t = registry.uiTexts.emplace(e);
        t.text = text;
        t.color = color;
        t.scale = scale;
    };

    auto make_centered_text = [&](const std::string& text, float center_x, float y, vec3 color, float scale, int z = 3) {
        const float text_w = text.size() * 15.f * scale;
        make_text(text, vec2(center_x - text_w * 0.5f, y), color, scale, z);
    };

    auto make_btn = [&](const std::string& label, int idx, vec2 pos, vec2 sz, int z = 3) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = idx;
        opt.is_hovered = false;
        opt.color = vec3(0.8f, 0.8f, 0.8f);
        opt.scale = 0.45f;
    };

    struct CharacterCardData {
        const char* name;
        const char* line1;
        const char* line2;
        const char* line3;
        const char* line4;
        const char* line5;
        const char* line6;
        const char* line7;
        const char* line8;
        const char* line9;
        const char* line10;
        const char* line11;
    };

    auto get_character_card_data = [&](CharacterType type) -> CharacterCardData {
        switch (type) {
        case CharacterType::Fence:
            return {
                "Fence",
                "Code Name: Fence-Weapon Specialist",
                "Real Name: Lukayev-Mikhailovich-Lin",
                "3 staff-forms:",
                "Hexline (Pistol)",
                "Spellburst (Shotgun)",
                "Aetherpierce (Sniper)",
                "Active Skill - Photon Charge:",
                "Charge current magic into photon mana",
                "Ultimate - Flash Break",
                "Releases a burst of photon magic that",
                "blinds and stuns nearby enemies"
            };
        case CharacterType::Yingxuan:
            return {
                "Yingxuan",
                "ACIA Probationary Agent",
                "Real Name: Shen Mingxu",
                "Core Mechanic: Talisman System",
                "Talismans recharge over time and empower abilities",
                "Precision hits on weak points consume one talisman",
                "The target is briefly stunned and marked with [Thunder Mark]",
                "Active Skill - Timely Guard",
                "Creates a protective barrier that blocks a single attack",
                "Ultimate - Myriad Sword Convergence",
                "Summons a barrage of flying swords on both sides",
                "damaging enemies and ignoring terrain "
            };
        default:
            return {
                "Fence",
                "Code Name: Fence-Weapon Specialist",
                "Real Name: Lukayev-Mikhailovich-Lin",
                "3 staff-forms:",
                "Hexline (Pistol)",
                "Spellburst (Shotgun)",
                "Aetherpierce (Sniper)",
                "Active Skill - Photon Charge:",
                "Charge current magic into photon mana",
                "Ultimate - Flash Break",
                "Releases a burst of photon magic that",
                "blinds and stuns nearby enemies"
            };
        }
    };

    const CharacterType selected_character =
        (st.selected_character == CharacterType::Yingxuan)
            ? CharacterType::Yingxuan
            : CharacterType::Fence;
    const CharacterCardData card = get_character_card_data(selected_character);

    const float portrait_panel_x = w * 0.25f;
    const float portrait_panel_y = h * 0.50f;
    const vec2 portrait_panel_size = vec2(250.f, 300.f);

    {
        Entity panel = Entity();
        Motion& m = registry.motions.emplace(panel);
        m.position = vec2(portrait_panel_x, portrait_panel_y);
        m.scale = portrait_panel_size;
        registry.renderRequests.insert(panel, {
            TEXTURE_ASSET_ID::UI_PANEL_DARK,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(panel);
        ui.screen_id = BS;
        ui.z_index = 2;
    }

    {
        Entity portrait = Entity();
        Motion& m = registry.motions.emplace(portrait);
        m.position = vec2(portrait_panel_x, portrait_panel_y + 16.f);
        m.scale = vec2(180.f, 180.f);
        const TEXTURE_ASSET_ID portrait_texture =
            (selected_character == CharacterType::Yingxuan)
                ? TEXTURE_ASSET_ID::PLAYER_YINGXUAN_HEAD
                : TEXTURE_ASSET_ID::PLAYER_FENCE_HEAD;
        registry.renderRequests.insert(portrait, {
            portrait_texture,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(portrait);
        ui.screen_id = BS;
        ui.z_index = 3;
    }

    const float arrow_y = h * 0.82f;
    const std::string page_str =
        std::to_string(st.char_page + 1) + " / " + std::to_string(std::max(1, st.char_page_max));
    make_btn("<", 110, vec2(portrait_panel_x - 60.f, arrow_y), vec2(35.f, 30.f));
    make_centered_text(page_str, portrait_panel_x - 10.f, arrow_y - 8.f, vec3(0.9f), 0.35f);
    make_btn(">", 111, vec2(portrait_panel_x + 60.f, arrow_y), vec2(35.f, 30.f));

    const float info_x = w * 0.52f;
    const float text_left_x = info_x;

    make_text(card.name, vec2(text_left_x, h * 0.225f), vec3(1.f, 0.85f, 0.3f), 0.76f, 3);

    const char* detail_lines[] = {
        card.line1, card.line2, card.line3, card.line4, card.line5,
        card.line6, card.line7, card.line8, card.line9, card.line10, card.line11
    };
    float detail_y = h * 0.305f;
    for (const char* line : detail_lines) {
        make_text(line, vec2(text_left_x, detail_y), vec3(0.92f), 0.24f, 3);
        detail_y += h * 0.044f;
    }
}

//shop tab

void UISystem::build_shop_tab(float w, float h) {
    auto& st = base_state;
    auto snap = [](float value) {
        return std::round(value);
    };
    auto snap_vec = [&](vec2 value) {
        return vec2(snap(value.x), snap(value.y));
    };

    auto make_text = [&](const std::string& text, vec2 pos, vec3 color, float scale, int z = 3) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = snap_vec(pos);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
        UIText& t = registry.uiTexts.emplace(e);
        t.text = text;
        t.color = color;
        t.scale = scale;
    };

    auto make_slot_btn = [&](int index, vec2 position, vec2 size, int z_botton = 3) {
        Entity e = Entity();
        Motion& motion = registry.motions.emplace(e);
        motion.position = snap_vec(position);
        motion.scale = snap_vec(size);

        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z_botton;

        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = "";
        opt.button_index = index;
        opt.is_hovered = false;
        opt.color = vec3(0.f);
        opt.scale = 0.001f;
    };

    auto make_slot_inner = [&](vec2 pos, vec2 sz, int slot_index, const char* owner, int z_inner = 4) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = snap_vec(pos);
        m.scale = snap_vec(vec2(std::max(1.f, sz.x - 4.f), std::max(1.f, sz.y - 4.f)));
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z_inner;
    };

    auto make_ctrl_btn = [&](const std::string& label, int idx, vec2 pos, vec2 sz) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = snap_vec(pos);
        m.scale = snap_vec(sz);
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = 6;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = idx;
        opt.is_hovered = false;
        opt.color = vec3(0.1f);
        opt.scale = 0.24f;
    };

    // titles
    make_text("Goods",     vec2(w * 0.30f, h * 0.19f), vec3(0.85f, 0.65f, 0.4f), 0.35f);
    make_text("Inventory", vec2(w * 0.70f, h * 0.19f), vec3(0.85f, 0.65f, 0.4f), 0.35f);

    const CanTrade* trade_ptr = nullptr;
    if (registry.canTrade.has(st.hall_merchant)) {
        trade_ptr = &registry.canTrade.get(st.hall_merchant);
    }

    std::vector<ItemId> shelf;
    if (trade_ptr) shelf = build_shop_shelf(*trade_ptr);
    const int COLS = 5, ROWS = 4, TOTAL = 20;
    float grid_top = h * 0.24f;
    float grid_h   = h * 0.58f;
    float pad = 2.f;

    // left
    float shop_x0 = w * 0.14f;
    float shop_w  = w * 0.32f;
    float cw = shop_w / COLS;
    float ch = grid_h / ROWS;
    float cell = std::min(cw, ch);

    //right
    float stash_x0 = w * 0.54f;
    float stash_w  = w * 0.32f;
    float rcw = stash_w / COLS;
    float rch = grid_h / ROWS;
    float rcell = std::min(rcw, rch);

    if (!trade_ptr) {
        make_text("(missing hall merchant)", vec2(w * 0.30f, h * 0.23f), vec3(0.55f), 0.22f);
    }

    for (int i = 0; i < TOTAL; i++) {
        float cx = shop_x0 + cw * ((i % COLS) + 0.5f);
        float cy = grid_top + ch * ((i / COLS) + 0.5f);

        int botton = 700 + i;
        vec2 cell_size = vec2(cell - pad, cell - pad);

        make_slot_btn(botton, vec2(cx, cy), cell_size, /*z_btn=*/2);
        make_slot_inner(vec2(cx, cy), cell_size, i, "goods", /*z_inner=*/3);

        if (trade_ptr && i < (int)shelf.size()) {
            ItemId id = shelf[i];
            const ItemDefinition& def = get_item_definition(id);

            Entity icon = Entity();
            Motion& im = registry.motions.emplace(icon);
            im.position = vec2(cx, cy);
            float icon_size = std::max(16.f, cell - 24.f);
            im.scale = vec2(icon_size, icon_size);
            registry.renderRequests.insert(icon, {
                def.texture,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& iu = registry.uiComponents.emplace(icon);
            iu.screen_id = BS;
            iu.z_index = 4;

            int buy_price = get_price_or_minus1(trade_ptr->buy_price, id);
            // int sell_price = get_price_or_minus1(trade_ptr->sell_price, id);

            std::string price_str = (buy_price >= 0) ? ("$" + std::to_string(buy_price)) : "--";
            make_text(price_str, vec2(cx, cy + cell * 0.30f), vec3(0.95f), 0.18f, 5);

            if (trade_ptr->use_stock) {
                int have = 0;
                auto it = trade_ptr->stock.find(id);
                if (it != trade_ptr->stock.end()) have = it->second;
                make_text("x" + std::to_string(have), vec2(cx + cell * 0.18f, cy + cell * 0.26f),
                          vec3(0.8f), 0.16f, 5);
            }
        }
    }

    struct SlotEntry { ItemId id; int qty; };
    std::vector<SlotEntry> stash_list;
    if (st.stash) {
        for (const auto& it : st.stash->items) {
            if (is_valid_item_id(it.id) && it.quantity > 0) stash_list.push_back({it.id, it.quantity});
        }
    }
    for (int i = 0; i < TOTAL; i++) {
        float cx = stash_x0 + rcw * ((i % COLS) + 0.5f);
        float cy = grid_top + rch * ((i / COLS) + 0.5f);

        int btn = 720 + i;
        vec2 cell_size = vec2(rcell - pad, rcell - pad);

        make_slot_btn(btn, vec2(cx, cy), cell_size, /*z_btn=*/2);
        make_slot_inner(vec2(cx, cy), cell_size, i, "stash", /*z_inner=*/3);

        if (i < (int)stash_list.size()) {
            ItemId id = stash_list[i].id;
            const ItemDefinition& def = get_item_definition(id);

            Entity icon = Entity();
            Motion& im = registry.motions.emplace(icon);
            im.position = vec2(cx, cy);
            float icon_size = std::max(16.f, rcell - 24.f);
            im.scale = vec2(icon_size, icon_size);
            registry.renderRequests.insert(icon, {
                def.texture,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& iu = registry.uiComponents.emplace(icon);
            iu.screen_id = BS;
            iu.z_index = 4;

            make_text("x" + std::to_string(stash_list[i].qty),
                      vec2(cx + rcell * 0.18f, cy + rcell * 0.26f), vec3(0.95f), 0.18f, 5);

            if (trade_ptr) {
                int sell_price = get_price_or_minus1(trade_ptr->sell_price, id);
                if (sell_price >= 0) {
                    make_text("+" + std::to_string(sell_price),
                              vec2(cx, cy + rcell * 0.30f), vec3(0.85f), 0.16f, 5);
                }
            }
        }
    }

    if (st.ctx_open && st.ctx_slot >= 0) {
        float ctx_cx, ctx_cy;

        if (!st.ctx_is_stash) {
            ctx_cx = shop_x0 + cw * ((st.ctx_slot % COLS) + 0.5f) + cw * 0.5f;
            ctx_cy = grid_top + ch * ((st.ctx_slot / COLS) + 0.5f);
        } else {
            ctx_cx = stash_x0 + rcw * ((st.ctx_slot % COLS) + 0.5f) + rcw * 0.5f;
            ctx_cy = grid_top + rch * ((st.ctx_slot / COLS) + 0.5f);
        }

        constexpr float menu_w = 110.f;
        constexpr float menu_h = 82.f;
        constexpr float btn_w = 96.f;
        constexpr float btn_h = 22.f;
        constexpr float menu_y_offset = 4.f;
        constexpr float row_text_shift = 3.f;
        const vec2 menu_center =
            get_hover_menu_center(vec2(ctx_cx, ctx_cy + menu_y_offset), vec2(menu_w, menu_h), false);
        const float menu_center_x = menu_center.x;
        const float menu_center_y = menu_center.y;
        const float btn_gap = (menu_h - btn_h * 3.f) / 4.f;
        const float menu_top = menu_center_y - menu_h * 0.5f;
        const float btn1_y = menu_top + btn_gap + btn_h * 0.5f + row_text_shift;
        const float btn2_y = btn1_y + btn_h + btn_gap;
        const float btn3_y = btn2_y + btn_h + btn_gap;

        {
            Entity mbg = Entity();
            Motion& mm = registry.motions.emplace(mbg);
            mm.position = vec2(menu_center_x, menu_center_y);
            mm.scale = vec2(menu_w, menu_h);
            registry.renderRequests.insert(mbg, {
                TEXTURE_ASSET_ID::UI_WHITE,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& mui = registry.uiComponents.emplace(mbg);
            mui.screen_id = BS;
            mui.z_index = 5;
        }

        if (!st.ctx_is_stash) {
            make_ctrl_btn("Inspect", 760, vec2(menu_center_x, btn1_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Buy One", 761, vec2(menu_center_x, btn2_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Buy Ten", 764, vec2(menu_center_x, btn3_y), vec2(btn_w, btn_h));
        } else {
            make_ctrl_btn("Inspect", 762, vec2(menu_center_x, btn1_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Sell One", 763, vec2(menu_center_x, btn2_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Sell Ten", 765, vec2(menu_center_x, btn3_y), vec2(btn_w, btn_h));
        }
    }
}

//loadout tab

void UISystem::build_loadout_tab(float w, float h) {
    auto& st = base_state;

    auto make_text = [&](const std::string& text, vec2 pos, vec3 color, float scale, int z = 3) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
        UIText& t = registry.uiTexts.emplace(e);
        t.text = text;
        t.color = color;
        t.scale = scale;
    };

    auto make_centered_text = [&](const std::string& text, float center_x, float y, vec3 color, float scale, int z = 3) {
        const float text_w = text.size() * 15.f * scale;
        make_text(text, vec2(center_x - text_w * 0.5f, y), color, scale, z);
    };

    auto make_slot_btn = [&](int idx, vec2 pos, vec2 sz) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = 2;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = "";
        opt.button_index = idx;
        opt.is_hovered = false;
        opt.color = vec3(0.f);
        opt.scale = 0.001f;
    };

    auto make_slot_inner = [&](vec2 pos, vec2 sz, int slot_index, const char* owner) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = vec2(std::max(1.f, sz.x - 4.f), std::max(1.f, sz.y - 4.f));
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = 3;
    };

    auto make_ctrl_btn = [&](const std::string& label, int idx, vec2 pos, vec2 sz) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz;
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = 6;
        UITextButton& opt = registry.uiTextButtons.emplace(e);
        opt.label = label;
        opt.button_index = idx;
        opt.is_hovered = false;
        opt.color = vec3(0.1f);
        opt.scale = 0.24f;
    };

    //stash 5×4
    const int COLS = 5, ROWS = 4, TOTAL = 20;
    float stash_x0 = w * 0.28f;
    float stash_w = w * 0.32f;
    float grid_top = h * 0.24f;
    float grid_h = h * 0.58f;
    float cw = stash_w / COLS;
    float ch = grid_h / ROWS;
    float cell = std::min(cw, ch);
    float pad = 2.f;

    auto make_panel = [&](vec2 pos, vec2 sz) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz;
        registry.renderRequests.insert(e, {
            TEXTURE_ASSET_ID::UI_PANEL_DARK,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = 1;
    };

    auto make_accent_frame = [&](vec2 pos, vec2 sz, int z = 1) {
        Entity e = Entity();
        Motion& m = registry.motions.emplace(e);
        m.position = pos;
        m.scale = sz + vec2(6.f, 6.f);
        registry.renderRequests.insert(e, {
            TEXTURE_ASSET_ID::UI_HIGHLIGHT,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
        });
        UIComponent& ui = registry.uiComponents.emplace(e);
        ui.screen_id = BS;
        ui.z_index = z;
    };

    const float skill_panel_center_x = w * 0.16f;
    const float skill_slot_gap = 14.f;
    const float skill_stack_h =
        cell * SkillItemInventory::MAX_SKILL_ITEMS +
        skill_slot_gap * (SkillItemInventory::MAX_SKILL_ITEMS - 1);
    const float skill_start_y = grid_top + std::max(0.f, (grid_h - skill_stack_h) * 0.5f);
    const float skill_panel_h = skill_stack_h + 42.f;
    const float skill_panel_w = cell + 38.f;

    make_centered_text("Passive Modules",
                       skill_panel_center_x,
                       h * 0.19f,
                       vec3(0.85f, 0.65f, 0.4f), 0.3f);
    make_panel(vec2(skill_panel_center_x, skill_start_y + skill_stack_h * 0.5f),
               vec2(skill_panel_w, skill_panel_h));

    for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; ++i) {
        const float cx = skill_panel_center_x;
        const float cy = skill_start_y + cell * 0.5f + i * (cell + skill_slot_gap);
        const vec2 cell_size = vec2(cell - pad, cell - pad);

        make_slot_btn(500 + i, vec2(cx, cy), cell_size);
        make_slot_inner(vec2(cx, cy), cell_size, i, "skill");

        if (st.loadout_skill_items != nullptr) {
            const SkillItemSlot& equipped = st.loadout_skill_items->slots[i];
            if (equipped.occupied) {
                make_accent_frame(vec2(cx, cy), cell_size);

                const ItemDefinition& def = get_item_definition(equipped.item_id);
                Entity icon = Entity();
                Motion& im = registry.motions.emplace(icon);
                im.position = vec2(cx, cy);
                const float icon_size = std::max(16.f, cell - 22.f);
                im.scale = vec2(icon_size, icon_size);
                registry.renderRequests.insert(icon, {
                    def.texture,
                    EFFECT_ASSET_ID::TEXTURED,
                    GEOMETRY_BUFFER_ID::SPRITE
                });
                UIComponent& iu = registry.uiComponents.emplace(icon);
                iu.screen_id = BS;
                iu.z_index = 4;
            }
        }
    }

    make_centered_text("Inventory", stash_x0 + stash_w * 0.5f, h * 0.19f, vec3(0.85f, 0.65f, 0.4f), 0.35f);

    struct SlotEntry {
        ItemId id;
        int qty;
    };
    std::vector<SlotEntry> stash_list;
    if (st.stash) {
        for (auto &item: st.stash->items) {
            if (!is_valid_item_id(item.id) || item.quantity <= 0) continue;
            stash_list.push_back({item.id, item.quantity});
        }
    }
    for (int i = 0; i < TOTAL; i++) {
        float cx = stash_x0 + cw * ((i % COLS) + 0.5f);
        float cy = grid_top + ch * ((i / COLS) + 0.5f);
        int btn = 510 + i;
        vec2 cell_size = vec2(cell - pad, cell - pad);
        make_slot_btn(btn, vec2(cx, cy), cell_size);
        make_slot_inner(vec2(cx, cy), cell_size, i, "stash");

        if (i < (int)stash_list.size()) {
            const ItemDefinition& def = get_item_definition(stash_list[i].id);
            Entity icon = Entity();
            Motion& im = registry.motions.emplace(icon);
            im.position = vec2(cx, cy);
            float icon_size = std::max(16.f, cell - 22.f);
            im.scale = vec2(icon_size, icon_size);
            registry.renderRequests.insert(icon, {
                def.texture,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& iu = registry.uiComponents.emplace(icon);
            iu.screen_id = BS;
            iu.z_index = 4;

            make_text("x" + std::to_string(stash_list[i].qty),
                      vec2(cx + cell * 0.18f, cy + cell * 0.26f), vec3(0.95f), 0.18f, 5);
        }
    }

    //Run Backpack 5×4
    float bp_x0 = w * 0.62f;
    float bp_w = w * 0.32f;
    float rcw = bp_w / COLS;
    float rch = grid_h / ROWS;
    float rcell = std::min(rcw, rch);

    make_centered_text("Backpack", bp_x0 + bp_w * 0.5f, h * 0.19f, vec3(0.85f, 0.65f, 0.4f), 0.35f);

    std::vector<SlotEntry> bp_list;
    if (st.run_backpack) {
        for (auto& item : st.run_backpack->items) {
            if (!is_valid_item_id(item.id) || item.quantity <= 0) continue;
            bp_list.push_back({item.id, item.quantity});
        }
    }
    for (int i = 0; i < TOTAL; i++) {
        float cx = bp_x0 + rcw * ((i % COLS) + 0.5f);
        float cy = grid_top + rch * ((i / COLS) + 0.5f);
        int btn = 550 + i;
        vec2 cell_size = vec2(rcell - pad, rcell - pad);
        if (i < (int)bp_list.size()) {
            const ItemDefinition& def = get_item_definition(bp_list[i].id);
            if (def.equippable_in_skill_list) {
                make_accent_frame(vec2(cx, cy), cell_size);
            }
        }
        make_slot_btn(btn, vec2(cx, cy), cell_size);
        make_slot_inner(vec2(cx, cy), cell_size, i, "backpack");

        if (i < (int)bp_list.size()) {
            const ItemDefinition& def = get_item_definition(bp_list[i].id);
            Entity icon = Entity();
            Motion& im = registry.motions.emplace(icon);
            im.position = vec2(cx, cy);
            float icon_size = std::max(16.f, rcell - 22.f);
            im.scale = vec2(icon_size, icon_size);
            registry.renderRequests.insert(icon, {
                def.texture,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& iu = registry.uiComponents.emplace(icon);
            iu.screen_id = BS;
            iu.z_index = 4;

            if (def.equippable_in_skill_list) {
                make_text("Passive",
                          vec2(cx, cy - rcell * 0.28f),
                          vec3(0.95f, 0.80f, 0.35f), 0.15f, 5);
            }
            make_text("x" + std::to_string(bp_list[i].qty),
                      vec2(cx + rcw * 0.18f, cy + rch * 0.26f), vec3(0.95f), 0.18f, 5);
        }
    }

    //capacity
    int used = 0;
    if (st.run_backpack) {
        for (auto& item : st.run_backpack->items) used += item.quantity;
    }
    make_text("Capacity: " + std::to_string(used) + " / " + std::to_string(st.loadout_capacity),
              vec2(w * 0.78f, h * 0.22f), vec3(0.8f), 0.28f);


    if (st.ctx_open && st.ctx_slot >= 0) {
        auto get_visible_slot_entry = [&](bool is_stash, int slot, SlotEntry& out) {
            const std::vector<SlotEntry>& list = is_stash ? stash_list : bp_list;
            if (slot < 0 || slot >= (int)list.size()) {
                return false;
            }
            out = list[slot];
            return true;
        };

        auto make_context_bg = [&](float cx, float cy, float menu_w, float menu_h) {
            Entity mbg = Entity();
            Motion& mm = registry.motions.emplace(mbg);
            mm.position = vec2(cx, cy);
            mm.scale = vec2(menu_w, menu_h);
            registry.renderRequests.insert(mbg, {
                TEXTURE_ASSET_ID::UI_WHITE,
                EFFECT_ASSET_ID::TEXTURED,
                GEOMETRY_BUFFER_ID::SPRITE
            });
            UIComponent& mui = registry.uiComponents.emplace(mbg);
            mui.screen_id = BS;
            mui.z_index = 5;
        };

        if (st.ctx_is_skill_slot) {
            const float ctx_cx = skill_panel_center_x + cell * 0.5f;
            const float ctx_cy = skill_start_y + cell * 0.5f + st.ctx_slot * (cell + skill_slot_gap);
            constexpr float menu_w = 110.f;
            constexpr float btn_w = 96.f;
            constexpr float btn_h = 22.f;
            constexpr float menu_y_offset = 4.f;
            constexpr float row_text_shift = 3.f;

            const bool slot_has_item =
                st.loadout_skill_items != nullptr &&
                st.ctx_slot >= 0 &&
                st.ctx_slot < SkillItemInventory::MAX_SKILL_ITEMS &&
                st.loadout_skill_items->slots[st.ctx_slot].occupied;

            SlotEntry selected_entry{};
            const bool has_selected_skill_item =
                st.selected_slot >= 0 &&
                get_visible_slot_entry(st.selected_is_stash, st.selected_slot, selected_entry) &&
                get_item_definition(selected_entry.id).equippable_in_skill_list;

            if (slot_has_item) {
                constexpr float menu_h = 58.f;
                const vec2 menu_center =
                    get_hover_menu_center(vec2(ctx_cx, ctx_cy + menu_y_offset), vec2(menu_w, menu_h), false);
                const float menu_center_x = menu_center.x;
                const float menu_center_y = menu_center.y;
                const float btn_gap = (menu_h - btn_h * 2.f) / 3.f;
                const float menu_top = menu_center_y - menu_h * 0.5f;
                const float btn1_y = menu_top + btn_gap + btn_h * 0.5f + row_text_shift;
                const float btn2_y = btn1_y + btn_h + btn_gap;

                make_context_bg(menu_center_x, menu_center_y, menu_w, menu_h);
                make_ctrl_btn("Inspect", 604, vec2(menu_center_x, btn1_y), vec2(btn_w, btn_h));
                make_ctrl_btn("Unequip", 606, vec2(menu_center_x, btn2_y), vec2(btn_w, btn_h));
            } else if (has_selected_skill_item) {
                constexpr float menu_h = 36.f;
                const vec2 menu_center =
                    get_hover_menu_center(vec2(ctx_cx, ctx_cy + menu_y_offset), vec2(menu_w, menu_h), false);
                const float menu_center_x = menu_center.x;
                const float menu_center_y = menu_center.y;
                const float btn1_y = menu_center_y + row_text_shift;

                make_context_bg(menu_center_x, menu_center_y, menu_w, menu_h);
                make_ctrl_btn("Equip", 605, vec2(menu_center_x, btn1_y), vec2(btn_w, btn_h));
            }
        } else {
            float ctx_cx, ctx_cy;
            if (st.ctx_is_stash) {
                ctx_cx = stash_x0 + cw * ((st.ctx_slot % COLS) + 0.5f) + cw * 0.5f;
                ctx_cy = grid_top + ch * ((st.ctx_slot / COLS) + 0.5f);
            } else {
                ctx_cx = bp_x0 + rcw * ((st.ctx_slot % COLS) + 0.5f) + rcw * 0.5f;
                ctx_cy = grid_top + rch * ((st.ctx_slot / COLS) + 0.5f);
            }

            SlotEntry ctx_entry{};
            const bool has_ctx_entry = get_visible_slot_entry(st.ctx_is_stash, st.ctx_slot, ctx_entry);
            const bool is_skill_item = has_ctx_entry &&
                get_item_definition(ctx_entry.id).equippable_in_skill_list;

            constexpr float menu_w = 110.f;
            constexpr float btn_w = 96.f;
            constexpr float btn_h = 22.f;
            constexpr float menu_y_offset = 4.f;
            constexpr float row_text_shift = 3.f;
            const int row_count = is_skill_item ? 4 : 3;
            const float menu_h = btn_h * row_count + 6.f + 4.f * (row_count - 1);
            const vec2 menu_center =
                get_hover_menu_center(vec2(ctx_cx, ctx_cy + menu_y_offset), vec2(menu_w, menu_h), false);
            const float menu_center_x = menu_center.x;
            const float menu_center_y = menu_center.y;
            const float btn_gap = (menu_h - btn_h * row_count) / (row_count + 1);
            const float menu_top = menu_center_y - menu_h * 0.5f;
            const float btn1_y = menu_top + btn_gap + btn_h * 0.5f + row_text_shift;
            const float btn2_y = btn1_y + btn_h + btn_gap;
            const float btn3_y = btn2_y + btn_h + btn_gap;
            const float btn4_y = btn3_y + btn_h + btn_gap;

            make_context_bg(menu_center_x, menu_center_y, menu_w, menu_h);
            make_ctrl_btn("Inspect", 602, vec2(menu_center_x, btn1_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Add One", 600, vec2(menu_center_x, btn2_y), vec2(btn_w, btn_h));
            make_ctrl_btn("Add All", 601, vec2(menu_center_x, btn3_y), vec2(btn_w, btn_h));
            if (is_skill_item) {
                make_ctrl_btn("Equip", 603, vec2(menu_center_x, btn4_y), vec2(btn_w, btn_h));
            }
        }
    }
}

