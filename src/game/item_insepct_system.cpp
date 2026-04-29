#include "game/item_insepct_system.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#include "engine/render/text_renderer.hpp"
#include "game/registry.hpp"

namespace {
    bool is_readable_document(ItemId id)
    {
        if (id >= ItemId::ReadableDocument_Fence_Weapon_1)
        {
            return true;
        } 
        else
        {
            return false;
        }

    }
}

void ItemInsepctSystem::open(ItemId id, GAME_SCREEN_ID screen,

    int hide_text_min_z, int hide_text_max_z,
    int z_base, float title_left_offset)

{
    if (!is_valid_item_id(id)) {
        close();
        return;
    }

    ensure_created(screen);
    set_screen(screen);
    set_layer_base(z_base);

    restore_underlay_text();
    hide_underlay_text(screen, hide_text_min_z, hide_text_max_z);

    current_item_ = id;
    is_open_ = true;

    const ItemDefinition& def = get_item_definition(id);
    const std::string full_name = def.name;
    std::string title_text = full_name;
    std::string subtitle_text;
    if (def.equippable_in_skill_list) {
        const size_t paren_pos = full_name.find(" (");
        if (paren_pos != std::string::npos) {
            title_text = full_name.substr(0, paren_pos);
            subtitle_text = full_name.substr(paren_pos + 1);
        }
    }
    if (registry.renderRequests.has(icon_)) {
        registry.renderRequests.get(icon_).used_texture = def.texture;
    }

    if (registry.motions.has(icon_)) {

        vec2 icon_scale = def.scale * 6.f;

        if (is_readable_document(id)) 
        {
            icon_scale = vec2(500.f, 500.f);

            Motion& icon_motion = registry.motions.get(icon_);
            icon_motion.position = vec2(WINDOW_WIDTH_PX * 0.5f, WINDOW_HEIGHT_PX * 0.5f);
        }
        else
        {
            const float largest_side = std::max(icon_scale.x, icon_scale.y);
            if (largest_side > 0.f && largest_side < 140.f) 
            {
                icon_scale *= (140.f / largest_side);
            }
        }
        
        registry.motions.get(icon_).scale = icon_scale;
    }

    if (registry.uiTexts.has(name_)) {
        registry.uiTexts.get(name_).text = title_text;
    }
    if (registry.uiTexts.has(subtitle_)) {
        registry.uiTexts.get(subtitle_).text = subtitle_text;
    }

    if (registry.motions.has(name_)) {
        float center_x = WINDOW_WIDTH_PX * 0.5f;
        float text_scale = 0.5f;
        float title_y = WINDOW_HEIGHT_PX * 0.36f;
        if (registry.motions.has(panel_)) {
            center_x = registry.motions.get(panel_).position.x;
        }
        if (registry.uiTexts.has(name_)) {
            text_scale = registry.uiTexts.get(name_).scale;
        }
        if (def.equippable_in_skill_list) {
            title_y = WINDOW_HEIGHT_PX * 0.33f;
            title_left_offset = 0.f;
        }
        const float text_w = TextRenderer::measureLoadedTextWidth(title_text, text_scale);
        registry.motions.get(name_).position =
            vec2(center_x - text_w * 0.5f - title_left_offset, title_y);
    }

    if (registry.motions.has(subtitle_)) {
        float center_x = WINDOW_WIDTH_PX * 0.5f;
        float subtitle_scale = 0.34f;
        if (registry.motions.has(panel_)) {
            center_x = registry.motions.get(panel_).position.x;
        }
        if (registry.uiTexts.has(subtitle_)) {
            subtitle_scale = registry.uiTexts.get(subtitle_).scale;
        }
        const float subtitle_w = TextRenderer::measureLoadedTextWidth(subtitle_text, subtitle_scale);
        registry.motions.get(subtitle_).position =
            vec2(center_x - subtitle_w * 0.5f, WINDOW_HEIGHT_PX * 0.39f);
    }

    if (registry.uiComponents.has(overlay_)) registry.uiComponents.get(overlay_).visible = true;
    if (registry.uiComponents.has(panel_)) registry.uiComponents.get(panel_).visible = true;
    if (registry.uiComponents.has(icon_)) registry.uiComponents.get(icon_).visible = true;
    if (registry.uiComponents.has(name_)) 
    {
        registry.uiComponents.get(name_).visible = !is_readable_document(id);
    }
        
    if (registry.uiComponents.has(subtitle_)) {
        registry.uiComponents.get(subtitle_).visible = !subtitle_text.empty();
    }
    if (registry.uiComponents.has(back_bg_)) registry.uiComponents.get(back_bg_).visible = true;
    if (registry.uiComponents.has(back_text_)) registry.uiComponents.get(back_text_).visible = true;
}

void ItemInsepctSystem::close()
{
    if (registry.uiComponents.has(overlay_)) registry.uiComponents.get(overlay_).visible = false;
    if (registry.uiComponents.has(panel_)) registry.uiComponents.get(panel_).visible = false;
    if (registry.uiComponents.has(icon_)) registry.uiComponents.get(icon_).visible = false;
    if (registry.uiComponents.has(name_)) registry.uiComponents.get(name_).visible = false;
    if (registry.uiComponents.has(subtitle_)) registry.uiComponents.get(subtitle_).visible = false;
    if (registry.uiComponents.has(back_bg_)) registry.uiComponents.get(back_bg_).visible = false;
    if (registry.uiComponents.has(back_text_)) registry.uiComponents.get(back_text_).visible = false;

    restore_underlay_text();
    is_open_ = false;
    current_item_ = ItemId::ITEM_COUNT;
}

bool ItemInsepctSystem::contains(vec2 mouse) const
{
    if (!registry.motions.has(panel_)) {
        return false;
    }

    const Motion& m = registry.motions.get(panel_);
    const float half_w = std::abs(m.scale.x) * 0.5f;
    const float half_h = std::abs(m.scale.y) * 0.5f;
    
    return mouse.x >= m.position.x - half_w &&
           mouse.x <= m.position.x + half_w &&
           mouse.y >= m.position.y - half_h &&
           mouse.y <= m.position.y + half_h;
}

bool ItemInsepctSystem::contains_back_button(vec2 mouse) const
{
    if (!registry.motions.has(back_bg_)) {
        return false;
    }

    const Motion& m = registry.motions.get(back_bg_);
    const float half_w = std::abs(m.scale.x) * 0.5f;
    const float half_h = std::abs(m.scale.y) * 0.5f;

    return mouse.x >= m.position.x - half_w &&
           mouse.x <= m.position.x + half_w &&
           mouse.y >= m.position.y - half_h &&
           mouse.y <= m.position.y + half_h;
}

void ItemInsepctSystem::on_mouse_move(vec2 mouse)
{
    if (!is_open_ || !registry.uiTexts.has(back_text_)) {
        return;
    }

    UIText& back = registry.uiTexts.get(back_text_);
    if (contains_back_button(mouse)) {
        back.color = vec3(1.f, 0.85f, 0.3f);
        back.scale = 0.50f;
    } else {
        back.color = vec3(0.8f, 0.8f, 0.8f);
        back.scale = 0.45f;
    }
}

void ItemInsepctSystem::set_screen(GAME_SCREEN_ID screen)
{
    screen_ = screen;

    auto update = [&](Entity entity) {
        if (registry.uiComponents.has(entity)) {
            registry.uiComponents.get(entity).screen_id = screen;
        }
    };

    update(overlay_);
    update(panel_);
    update(icon_);
    update(name_);
    update(subtitle_);
    update(back_bg_);
    update(back_text_);
}

bool ItemInsepctSystem::is_ui_alive() const
{
    return ui_created_ &&
        registry.uiComponents.has(overlay_) &&
        registry.uiComponents.has(panel_) &&
        registry.uiComponents.has(icon_) &&
        registry.uiComponents.has(name_) &&
        registry.uiComponents.has(subtitle_) &&
        registry.uiComponents.has(back_bg_) &&
        registry.uiComponents.has(back_text_);
}

void ItemInsepctSystem::invalidate()
{
    ui_created_ = false;
    is_open_ = false;
    current_item_ = ItemId::ITEM_COUNT;
    hidden_text_states_.clear();

    overlay_ = Entity::invalid();
    panel_ = Entity::invalid();
    icon_ = Entity::invalid();
    name_ = Entity::invalid();
    subtitle_ = Entity::invalid();
    back_bg_ = Entity::invalid();
    back_text_ = Entity::invalid();
}

void ItemInsepctSystem::ensure_created(GAME_SCREEN_ID screen)
{
    if (ui_created_ && is_ui_alive()) {
        set_screen(screen);
        return;
    }

    invalidate();
    create_ui(screen);
}

void ItemInsepctSystem::create_ui(GAME_SCREEN_ID screen)
{
    ui_created_ = true;
    screen_ = screen;

    const float w = WINDOW_WIDTH_PX;
    const float h = WINDOW_HEIGHT_PX;

    overlay_ = Entity();
    Motion& om = registry.motions.emplace(overlay_);
    om.position = vec2(w * 0.5f, h * 0.5f);
    om.scale = vec2(w, h);
    registry.renderRequests.insert(overlay_, {TEXTURE_ASSET_ID::UI_BLACK_50,
                                              EFFECT_ASSET_ID::TEXTURED,
                                              GEOMETRY_BUFFER_ID::SPRITE});
    UIComponent& ou = registry.uiComponents.emplace(overlay_);
    ou.screen_id = screen;
    ou.z_index = 21;
    ou.visible = false;

    panel_ = Entity();
    Motion& pm = registry.motions.emplace(panel_);
    pm.position = vec2(w * 0.5f, h * 0.5f);
    pm.scale = vec2(760.f, 620.f);
    registry.renderRequests.insert(panel_, {TEXTURE_ASSET_ID::UI_PANEL_DARK,
                                            EFFECT_ASSET_ID::TEXTURED,
                                            GEOMETRY_BUFFER_ID::SPRITE});
    UIComponent& pu = registry.uiComponents.emplace(panel_);
    pu.screen_id = screen;
    pu.z_index = 22;
    pu.visible = false;

    icon_ = Entity();
    Motion& xm = registry.motions.emplace(icon_);
    xm.position = vec2(w * 0.5f, h * 0.58f);
    xm.scale = vec2(520.f, 520.f);
    registry.renderRequests.insert(icon_, {TEXTURE_ASSET_ID::ITEM_GOLD,
                                           EFFECT_ASSET_ID::TEXTURED,
                                           GEOMETRY_BUFFER_ID::SPRITE});
    UIComponent& xu = registry.uiComponents.emplace(icon_);
    xu.screen_id = screen;
    xu.z_index = 23;
    xu.visible = false;

    name_ = Entity();
    Motion& nm = registry.motions.emplace(name_);
    nm.position = vec2(w * 0.5f, h * 0.36f);
    UIComponent& nu = registry.uiComponents.emplace(name_);
    nu.screen_id = screen;
    nu.z_index = 23;
    nu.visible = false;
    UIText& nt = registry.uiTexts.emplace(name_);
    nt.text = "";
    nt.color = vec3(1.f, 0.9f, 0.4f);
    nt.scale = 0.5f;

    subtitle_ = Entity();
    Motion& sm = registry.motions.emplace(subtitle_);
    sm.position = vec2(w * 0.5f, h * 0.39f);
    UIComponent& su = registry.uiComponents.emplace(subtitle_);
    su.screen_id = screen;
    su.z_index = 23;
    su.visible = false;
    UIText& st = registry.uiTexts.emplace(subtitle_);
    st.text = "";
    st.color = vec3(1.f, 0.9f, 0.4f);
    st.scale = 0.34f;

    back_bg_ = Entity();
    Motion& bm = registry.motions.emplace(back_bg_);
    bm.position = vec2(w * 0.10f, h * 0.94f);
    bm.scale = vec2(110.f, 35.f);
    UIComponent& bu = registry.uiComponents.emplace(back_bg_);
    bu.screen_id = screen;
    bu.z_index = 23;
    bu.visible = false;

    back_text_ = Entity();
    Motion& tm = registry.motions.emplace(back_text_);
    tm.position = vec2(w * 0.10f, h * 0.94f);
    UIComponent& tu = registry.uiComponents.emplace(back_text_);
    tu.screen_id = screen;
    tu.z_index = 24;
    tu.visible = false;
    UIText& tt = registry.uiTexts.emplace(back_text_);
    tt.text = "Back";
    tt.color = vec3(0.8f, 0.8f, 0.8f);
    tt.scale = 0.45f;
}

void ItemInsepctSystem::set_layer_base(int z_base)
{
    if (registry.uiComponents.has(overlay_)) registry.uiComponents.get(overlay_).z_index = z_base;
    if (registry.uiComponents.has(panel_)) registry.uiComponents.get(panel_).z_index = z_base + 1;
    if (registry.uiComponents.has(icon_)) registry.uiComponents.get(icon_).z_index = z_base + 2;
    if (registry.uiComponents.has(name_)) registry.uiComponents.get(name_).z_index = z_base + 2;
    if (registry.uiComponents.has(subtitle_)) registry.uiComponents.get(subtitle_).z_index = z_base + 2;
    if (registry.uiComponents.has(back_bg_)) registry.uiComponents.get(back_bg_).z_index = z_base + 2;
    if (registry.uiComponents.has(back_text_)) registry.uiComponents.get(back_text_).z_index = z_base + 3;
}

void ItemInsepctSystem::hide_underlay_text(GAME_SCREEN_ID screen, int min_z, int max_z)
{
    hidden_text_states_.clear();

    const std::vector<Entity> ui_entities = registry.uiComponents.entities;
    for (Entity e : ui_entities) {
        if (!registry.uiComponents.has(e)) continue;
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id != screen) continue;
        if (ui.z_index < min_z || ui.z_index > max_z) continue;
        if (!ui.visible) continue;
        if (!registry.uiTexts.has(e) && !registry.uiTextButtons.has(e)) continue;
        if (e == name_ || e == subtitle_) continue;

        hidden_text_states_.push_back({e, ui.visible});
        ui.visible = false;
    }
}

void ItemInsepctSystem::restore_underlay_text()
{
    for (const HiddenTextState& state : hidden_text_states_) {
        if (registry.uiComponents.has(state.entity)) {
            registry.uiComponents.get(state.entity).visible = state.was_visible;
        }
    }
    hidden_text_states_.clear();
}
