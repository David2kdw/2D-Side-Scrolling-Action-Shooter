#pragma once

#include "engine/common/common.hpp"
#include "game/registry.hpp"

class BossAnimationSystem {
public:
    void init();

    void build_default_clip_library();

    void step(float elapsed_ms);

    void play_clip(Entity entity, BossAnimationClipId clip_id, bool restart = true);

    const BossAnimationClip* find_clip(BossAnimationClipId clip_id) const;
    BossAnimationClipId get_active_clip(Entity entity) const;
    bool is_clip_finished(Entity entity) const;
    bool has_reached_keyframe(Entity entity, BossKeyframeId keyframe) const;
    bool consume_keyframe_event(Entity entity, BossKeyframeId keyframe);

    // One clip per boss action
    // textures and enum keyframes are set in matching order
    // play_clip starts a clip, and step advances it and updates the texture

    void register_father_idle_clip();
    void register_father_walk_clip();
    void register_father_slam_clip();
    void register_father_double_combo_clip();
    void register_father_lunge_shove_clip();
    void register_father_turn_sweep_clip();
    void register_father_charge_rush_clip();
    void register_father_charge_rush_impact_clip();
    void register_father_rapid_combo_clip();
    void register_father_disabled_clip();
    void register_father_revive_clip();

    void register_core_idle_clip();
    void register_core_shielded_clip();
    void register_core_exposed_clip();
    void register_core_terminal_clip();

private:
    float get_clip_duration_s(const BossAnimationClip& clip) const;
    void emit_keyframes_between(BossAnimationState& state, const BossAnimationClip& clip, float start_time_s, float end_time_s);
    void apply_current_texture(Entity entity, BossAnimationState& state, const BossAnimationClip& clip);
    void register_clip(const BossAnimationClip& clip);

    std::vector<BossAnimationClip> clip_library;
};
