#include "game/hud_system.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "engine/render/render_system.hpp"
#include "engine/render/render_types.hpp"
#include "game/components.hpp"
#include "game/item.hpp"
#include "game/registry.hpp"

namespace {

bool g_hud_enabled = true;

float clamp_ratio(float value, float max_value) {
    if (max_value <= 0.f) {
        return 0.f;
    }
    return std::clamp(value / max_value, 0.f, 1.f);
}

void draw_filled_bar(RenderSystem& renderer,
                     vec2 center,
                     vec2 size,
                     float ratio,
                     const vec3& fill_color) {
    constexpr float border = 2.f;

    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_GRAY, center, size, vec3(0.22f, 0.22f, 0.22f));

    const vec2 inner_size = vec2(std::max(1.f, size.x - border * 2.f),
                                 std::max(1.f, size.y - border * 2.f));
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE, center, inner_size, vec3(0.10f, 0.10f, 0.10f));

    const float fill_width = inner_size.x * std::clamp(ratio, 0.f, 1.f);
    if (fill_width <= 0.f) {
        return;
    }

    const float left = center.x - inner_size.x * 0.5f;
    const float fill_center_x = left + fill_width * 0.5f;
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                              vec2(fill_center_x, center.y),
                              vec2(fill_width, inner_size.y),
                              fill_color);
}

void draw_panel(RenderSystem& renderer,
                vec2 center,
                vec2 size,
                const vec3& frame_color,
                const vec3& fill_color) {
    constexpr float border = 2.f;
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_GRAY, center, size, frame_color);
    renderer.drawScreenSprite(
        TEXTURE_ASSET_ID::UI_WHITE,
        center,
        vec2(std::max(1.f, size.x - border * 2.f), std::max(1.f, size.y - border * 2.f)),
        fill_color);
}

void draw_talisman_slot(RenderSystem& renderer, vec2 center, vec2 size, bool filled) {
    const vec3 frame_color = filled ? vec3(0.82f, 0.62f, 0.22f) : vec3(0.28f, 0.25f, 0.20f);
    const vec3 paper_color = filled ? vec3(0.98f, 0.89f, 0.58f) : vec3(0.24f, 0.22f, 0.18f);
    const vec3 seal_color = filled ? vec3(0.78f, 0.18f, 0.12f) : vec3(0.34f, 0.18f, 0.14f);
    const vec3 rune_color = filled ? vec3(0.62f, 0.12f, 0.08f) : vec3(0.18f, 0.10f, 0.08f);

    draw_panel(renderer, center, size, frame_color, paper_color);

    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                              vec2(center.x, center.y - size.y * 0.28f),
                              vec2(size.x * 0.62f, size.y * 0.16f),
                              seal_color);
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                              vec2(center.x, center.y + size.y * 0.02f),
                              vec2(size.x * 0.16f, size.y * 0.52f),
                              rune_color);
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                              vec2(center.x, center.y + size.y * 0.14f),
                              vec2(size.x * 0.40f, size.y * 0.08f),
                              rune_color);
}

void draw_bottom_fill(RenderSystem& renderer,
                      vec2 center,
                      vec2 size,
                      float ratio,
                      const vec3& fill_color) {
    constexpr float inset = 4.f;
    const vec2 inner_size = vec2(std::max(1.f, size.x - inset * 2.f), std::max(1.f, size.y - inset * 2.f));
    const float fill_height = inner_size.y * std::clamp(ratio, 0.f, 1.f);
    if (fill_height <= 0.f) {
        return;
    }

    const float bottom = center.y + inner_size.y * 0.5f;
    const float fill_center_y = bottom - fill_height * 0.5f;
    renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                              vec2(center.x, fill_center_y),
                              vec2(inner_size.x, fill_height),
                              fill_color);
}

void draw_disc(RenderSystem& renderer, vec2 center, float radius, const vec3& color) {
    constexpr int strips = 72;
    for (int i = 0; i < strips; ++i) {
        const float t0 = -1.f + 2.f * (float)i / (float)strips;
        const float t1 = -1.f + 2.f * (float)(i + 1) / (float)strips;
        const float y0 = t0 * radius;
        const float y1 = t1 * radius;
        const float y = 0.5f * (y0 + y1);
        const float half_w = std::sqrt(std::max(0.f, radius * radius - y * y));
        const float strip_h = std::max(1.f, std::abs(y1 - y0));
        renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                                  vec2(center.x, center.y + y),
                                  vec2(half_w * 2.f, strip_h),
                                  color);
    }
}

void draw_ring(RenderSystem& renderer,
               vec2 center,
               float radius,
               float thickness,
               float ratio,
               const vec3& base_color,
               const vec3& fill_color,
               const vec3& inner_fill_color) {
    draw_disc(renderer, center, radius, base_color);
    draw_disc(renderer, center, std::max(1.f, radius - thickness), inner_fill_color);

    constexpr int segments = 72;
    const float clamped_ratio = std::clamp(ratio, 0.f, 1.f);
    const float orbit_radius = std::max(1.f, radius - thickness * 0.5f);
    const float segment_len = std::max(3.f, 2.f * orbit_radius * 3.1415926f / (float)segments * 0.82f);
    const float segment_thickness = std::max(3.f, thickness * 0.78f);
    const int filled_segments = (int)std::round(clamped_ratio * (float)segments);
    for (int i = 0; i < filled_segments; ++i) {
        const float theta = -3.1415926f * 0.5f + 2.f * 3.1415926f * ((float)i + 0.5f) / (float)segments;
        const vec2 offset = vec2(std::cos(theta), std::sin(theta)) * orbit_radius;
        const float angle_deg = glm::degrees(theta) + 90.f;
        renderer.drawScreenSprite(TEXTURE_ASSET_ID::UI_WHITE,
                                  center + offset,
                                  vec2(segment_len, segment_thickness),
                                  fill_color,
                                  angle_deg);
    }
}

} // namespace

void HUDSystem::set_enabled(bool enabled) {
    g_hud_enabled = enabled;
}

bool HUDSystem::is_enabled() {
    return g_hud_enabled;
}

void HUDSystem::draw(RenderSystem& renderer, GAME_SCREEN_ID current_screen) const {
    if (!g_hud_enabled || current_screen != GAME_SCREEN_ID::PLAYING_SCREEN || registry.players.entities.empty()) {
        return;
    }

    const Entity player = registry.players.entities[0];
    draw_player_hud(renderer, player);
    draw_skill_hud(renderer, player);
    draw_pollution(renderer);
}

void HUDSystem::draw_player_hud(RenderSystem& renderer, Entity player) const {
    if (!registry.players.has(player)) {
        return;
    }

    CharacterType type = CharacterType::Prototype;
    if (registry.characterIdentities.has(player)) {
        type = registry.characterIdentities.get(player).type;
    }

    const Player& p = registry.players.get(player);

    constexpr float left = 22.f;
    constexpr float top = 22.f;
    const vec2 portrait_size = vec2(64.f, 64.f);
    const vec2 hp_bar_size = vec2(220.f, 20.f);
    const vec2 ammo_bar_size = vec2(190.f, 16.f);

    const vec2 portrait_center = vec2(left + 39.f, top + 39.f);
    const float bars_left = left + 78.f + 18.f;
    const vec2 hp_center = vec2(bars_left + hp_bar_size.x * 0.5f, top + 18.f);
    const vec2 ammo_center = vec2(bars_left + ammo_bar_size.x * 0.5f, top + 46.f);

    renderer.drawScreenSprite(get_portrait_texture(type), portrait_center, portrait_size, vec3(1.f));

    float hp_ratio = 0.f;
    int hp_value = 0;
    int hp_max = 0;
    if (registry.health.has(player)) {
        const Health& hp = registry.health.get(player);
        hp_ratio = clamp_ratio(hp.hp, hp.max_hp);
        hp_value = (int)std::round(std::max(0.f, hp.hp));
        hp_max = (int)std::round(std::max(0.f, hp.max_hp));
    }
    draw_filled_bar(renderer, hp_center, hp_bar_size, hp_ratio, vec3(0.90f, 0.20f, 0.24f));

    char hp_buffer[32];
    std::snprintf(hp_buffer, sizeof(hp_buffer), "%d / %d", hp_value, hp_max);
    renderer.renderText(hp_buffer, bars_left + 8.f, hp_center.y - 6.f, 0.26f, vec3(0.96f, 0.96f, 0.96f));

    const float ammo_ratio = clamp_ratio((float)p.current_magic, (float)p.magic_capacity);
    draw_filled_bar(renderer, ammo_center, ammo_bar_size, ammo_ratio, vec3(0.24f, 0.55f, 0.96f));

    char ammo_buffer[32];
    std::snprintf(ammo_buffer, sizeof(ammo_buffer), "%d / %d", p.current_magic, p.magic_capacity);
    renderer.renderText(ammo_buffer, bars_left + 4.f, ammo_center.y - 4.f, 0.20f, vec3(0.92f, 0.96f, 1.0f));

    if (type == CharacterType::Yingxuan && registry.talismanResources.has(player)) {
        constexpr int talisman_slots = 5;
        const TalismanResource& talisman = registry.talismanResources.get(player);
        const int filled_slots = std::clamp(talisman.current, 0, talisman_slots);

        const vec2 talisman_size = vec2(24.f, 36.f);
        constexpr float talisman_gap = 8.f;
        const float total_width =
            talisman_slots * talisman_size.x + (talisman_slots - 1) * talisman_gap;
        const float talisman_start_x = ammo_center.x - total_width * 0.5f + talisman_size.x * 0.5f;
        const float talisman_center_y =
            ammo_center.y + ammo_bar_size.y * 0.5f + 10.f + talisman_size.y * 0.5f;

        for (int i = 0; i < talisman_slots; ++i) {
            draw_talisman_slot(renderer,
                               vec2(talisman_start_x + i * (talisman_size.x + talisman_gap),
                                    talisman_center_y),
                               talisman_size,
                               i < filled_slots);
        }
    }

    // draw_auxiliary_left_hud(renderer, player, top + 78.f + 22.f);
}

void HUDSystem::draw_skill_hud(RenderSystem& renderer, Entity player) const {
    const float h = (float)WINDOW_HEIGHT_PX;

    const float q_radius = 44.f;
    const float e_radius = 30.f;
    constexpr float left_margin = 28.f;
    constexpr float bottom_margin = 28.f;
    constexpr float skill_gap = 18.f;
    const vec2 q_center = vec2(left_margin + q_radius, h - bottom_margin - q_radius - 34.f);
    const vec2 e_center = vec2(q_center.x + q_radius + e_radius + skill_gap, q_center.y + 8.f);

    vec3 q_ring_base = vec3(0.30f, 0.32f, 0.36f);
    vec3 q_fill = vec3(0.08f, 0.09f, 0.12f);
    vec3 q_progress = vec3(0.32f, 0.68f, 1.00f);
    std::string q_subtext;
    float q_progress_ratio = 0.f;
    bool q_ready = false;

    if (registry.skill_q.has(player)) {
        const Skill_Q& qskill = registry.skill_q.get(player);
        q_progress_ratio = (qskill.cast_cost > 0.f)
            ? std::clamp(qskill.current_charge / qskill.cast_cost, 0.f, 1.f)
            : 0.f;
        q_ready = qskill.current_charge >= qskill.cast_cost;
        if (q_ready) {
            q_ring_base = vec3(0.42f, 0.34f, 0.14f);
            q_fill = vec3(0.16f, 0.12f, 0.05f);
            q_progress = vec3(1.00f, 0.82f, 0.34f);
            q_subtext = "READY";
        } else {
            q_subtext = std::to_string((int)std::round(q_progress_ratio * 100.f)) + "%";
        }
    }

    draw_ring(renderer, q_center, q_radius, 7.f, q_progress_ratio, q_ring_base, q_progress, q_fill);

    const float q_label_scale = 0.72f;
    renderer.renderText("Q",
                        q_center.x - renderer.measureTextWidth("Q", q_label_scale) * 0.5f,
                        q_center.y - 13.f,
                        q_label_scale,
                        q_ready ? vec3(1.0f, 0.95f, 0.85f) : vec3(0.92f, 0.92f, 0.96f));

    if (!q_subtext.empty()) {
        const float q_sub_scale = q_ready ? 0.22f : 0.24f;
        renderer.renderText(q_subtext,
                            q_center.x - renderer.measureTextWidth(q_subtext, q_sub_scale) * 0.5f,
                            q_center.y + 16.f,
                            q_sub_scale,
                            q_ready ? vec3(1.00f, 0.86f, 0.42f) : vec3(0.72f, 0.84f, 1.00f));
    }

    vec3 e_ring_base = vec3(0.30f, 0.32f, 0.36f);
    vec3 e_fill = vec3(0.08f, 0.09f, 0.12f);
    vec3 e_progress = vec3(0.28f, 0.82f, 0.48f);
    std::string e_subtext = "READY";
    float e_ready_ratio = 1.f;
    bool e_active = false;
    bool e_ready = true;

    if (registry.characterIdentities.has(player) &&
        registry.characterIdentities.get(player).type == CharacterType::Yingxuan &&
        registry.yingxuanShields.has(player)) {
        const YingxuanShield& shield = registry.yingxuanShields.get(player);
        e_active = shield.active;
        if (shield.active) {
            e_ring_base = vec3(0.20f, 0.54f, 0.62f);
            e_fill = vec3(0.06f, 0.16f, 0.20f);
            e_progress = vec3(0.42f, 0.92f, 1.00f);
            e_ready_ratio = 1.f;
            e_subtext = "ON";
        } else if (shield.cooldown_remaining_ms > 0.f) {
            e_ready = false;
            e_ring_base = vec3(0.34f, 0.18f, 0.14f);
            e_fill = vec3(0.16f, 0.08f, 0.06f);
            e_progress = vec3(0.42f, 0.78f, 1.00f);
            e_ready_ratio = std::clamp(
                1.f - shield.cooldown_remaining_ms / std::max(1.f, shield.cooldown_ms), 0.f, 1.f);
            char seconds[16];
            std::snprintf(seconds, sizeof(seconds), "%.1f", shield.cooldown_remaining_ms / 1000.f);
            e_subtext = seconds;
        }
    } else if (registry.skill_e.has(player)) {
        const Skill_E& eskill = registry.skill_e.get(player);
        if (eskill.remaining_cd_ms > 0.f) {
            e_ready = false;
            e_ring_base = vec3(0.34f, 0.18f, 0.14f);
            e_fill = vec3(0.16f, 0.08f, 0.06f);
            e_progress = vec3(0.42f, 0.78f, 1.00f);
            e_ready_ratio = std::clamp(
                1.f - eskill.remaining_cd_ms / std::max(1.f, eskill.cooldown_ms), 0.f, 1.f);
            char seconds[16];
            std::snprintf(seconds, sizeof(seconds), "%.1f", eskill.remaining_cd_ms / 1000.f);
            e_subtext = seconds;
        }
    }

    if (e_ready && !e_active) {
        e_ring_base = vec3(0.22f, 0.42f, 0.20f);
        e_fill = vec3(0.07f, 0.14f, 0.07f);
        e_progress = vec3(0.56f, 0.94f, 0.54f);
    }

    draw_ring(renderer, e_center, e_radius, 6.f, e_ready_ratio, e_ring_base, e_progress, e_fill);

    const float e_label_scale = 0.48f;
    renderer.renderText("E",
                        e_center.x - renderer.measureTextWidth("E", e_label_scale) * 0.5f,
                        e_center.y - 8.f,
                        e_label_scale,
                        (e_ready || e_active) ? vec3(0.96f, 0.96f, 0.98f) : vec3(0.92f, 0.90f, 0.88f));

    if (!e_subtext.empty()) {
        const float e_sub_scale = 0.20f;
        renderer.renderText(e_subtext,
                            e_center.x - renderer.measureTextWidth(e_subtext, e_sub_scale) * 0.5f,
                            e_center.y + 10.f,
                            e_sub_scale,
                            e_ready ? vec3(0.62f, 1.0f, 0.62f)
                                    : (e_active ? vec3(0.48f, 0.94f, 1.0f)
                                                : vec3(1.0f, 0.72f, 0.50f)));
    }
}

void HUDSystem::draw_auxiliary_left_hud(RenderSystem& renderer, Entity player, float start_y) const {
    float hud_x = 22.0f;
    float hud_y = start_y;
    constexpr float line_height = 35.0f;

    if (registry.characterIdentities.has(player) &&
        registry.characterIdentities.get(player).type == CharacterType::Yingxuan &&
        registry.talismanResources.has(player)) {
        const TalismanResource& talisman = registry.talismanResources.get(player);
        std::string talisman_text =
            "Talisman: " + std::to_string(talisman.current) + "/" + std::to_string(talisman.max);
        renderer.renderText(talisman_text, hud_x, hud_y, 0.5f, vec3(0.95f, 0.85f, 0.45f));
        hud_y += line_height;
    }

    if (registry.characterIdentities.has(player) &&
        registry.characterIdentities.get(player).type == CharacterType::Yingxuan &&
        registry.yingxuanShields.has(player)) {
        const YingxuanShield& shield = registry.yingxuanShields.get(player);

        std::string e_text;
        vec3 e_color;

        if (shield.active) {
            char buffer[48];
            std::snprintf(buffer, sizeof(buffer), "E: Shield %.0f", shield.current_shield_hp);
            e_text = buffer;
            e_color = vec3(0.5f, 0.9f, 1.0f);
        } else if (shield.cooldown_remaining_ms > 0.f) {
            const float seconds = shield.cooldown_remaining_ms / 1000.f;
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "E: %.1fs", seconds);
            e_text = buffer;
            e_color = vec3(1.0f, 0.35f, 0.35f);
        } else {
            e_text = "E: Ready";
            e_color = vec3(0.35f, 1.0f, 0.35f);
        }

        renderer.renderText(e_text, hud_x, hud_y, 0.5f, e_color);
        hud_y += line_height;
    } else if (registry.skill_e.has(player)) {
        const Skill_E& eskill = registry.skill_e.get(player);

        std::string e_text;
        vec3 e_color;

        if (eskill.remaining_cd_ms > 0.f) {
            const float seconds = eskill.remaining_cd_ms / 1000.f;
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "E: %.1fs", seconds);
            e_text = buffer;
            e_color = vec3(1.0f, 0.35f, 0.35f);
        } else {
            e_text = "E: Ready";
            e_color = vec3(0.35f, 1.0f, 0.35f);
        }

        renderer.renderText(e_text, hud_x, hud_y, 0.5f, e_color);
        hud_y += line_height;
    }

    if (registry.skill_q.has(player)) {
        const Skill_Q& qskill = registry.skill_q.get(player);
        const std::string q_text = "Q: " + std::to_string((int)qskill.current_charge) +
                                   "/" + std::to_string((int)qskill.max_charge);

        const vec3 q_color =
            (qskill.current_charge >= qskill.cast_cost)
                ? vec3(0.35f, 1.0f, 0.35f)
                : vec3(0.5f, 0.8f, 1.0f);

        renderer.renderText(q_text, hud_x, hud_y, 0.5f, q_color);
        hud_y += line_height;
    }

    if (registry.inventory.has(player)) {
        const auto& items = registry.inventory.get(player).items;
        for (const auto& item : items) {
            const ItemDefinition& def = get_item_definition(item.id);
            const std::string item_text = std::string(def.name) + ": " + std::to_string(item.quantity);
            renderer.renderText(item_text, hud_x, hud_y, 0.4f, vec3(1.0f, 1.0f, 1.0f));
            hud_y += line_height * 0.8f;
        }
    }
}

void HUDSystem::draw_pollution(RenderSystem& renderer) const {
    if (registry.pollutionStates.entities.empty()) {
        return;
    }

    const PollutionState& pol = registry.pollutionStates.get(registry.pollutionStates.entities[0]);
    const int pol_int = (int)std::round(pol.value);
    const std::string pol_text = "Pollution: " + std::to_string(pol_int) + "%";
    renderer.renderText(pol_text, 20.f, WINDOW_HEIGHT_PX - 34.f, 0.45f, vec3(0.6f, 1.0f, 0.6f));
}

TEXTURE_ASSET_ID HUDSystem::get_portrait_texture(CharacterType type) const {
    switch (type) {
    case CharacterType::Fence:
        return TEXTURE_ASSET_ID::PLAYER_FENCE_HEAD;
    case CharacterType::Yingxuan:
        return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_HEAD;
    default:
        return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_HEAD;
    }
}
