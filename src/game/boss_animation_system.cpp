#include "game/boss_animation_system.hpp"

#include <algorithm>
#include <cmath>

namespace {
struct NamedKeyframe {
    BossKeyframeId id;
    float time_s;
};

BossAnimationClip make_clip(
    BossAnimationClipId clip_id,
    std::initializer_list<TEXTURE_ASSET_ID> textures,
    std::initializer_list<NamedKeyframe> keyframes,
    bool looping)
{
    BossAnimationClip clip{};
    clip.clip = clip_id;
    clip.looping = looping;
    clip.textures.assign(textures.begin(), textures.end());

    for (const NamedKeyframe& authored_keyframe : keyframes) {
        BossAnimationKeyframe keyframe{};
        keyframe.id = authored_keyframe.id;
        keyframe.time_s = authored_keyframe.time_s;
        clip.keyframes.push_back(keyframe);
    }
    return clip;
}
}

void BossAnimationSystem::init()
{
    clip_library.clear();
    build_default_clip_library();
}

void BossAnimationSystem::build_default_clip_library()
{
    register_father_idle_clip();
    register_father_walk_clip();
    register_father_slam_clip();
    register_father_double_combo_clip();
    register_father_lunge_shove_clip();
    register_father_turn_sweep_clip();
    register_father_charge_rush_clip();
    register_father_charge_rush_impact_clip();
    register_father_rapid_combo_clip();
    register_father_disabled_clip();
    register_father_revive_clip();
    register_core_idle_clip();
    register_core_shielded_clip();
    register_core_exposed_clip();
    register_core_terminal_clip();
}

void BossAnimationSystem::step(float elapsed_ms)
{
    float dt = elapsed_ms / 1000.f;
    for (Entity entity : registry.bossAnimationStates.entities) {
        if (!registry.bossAnimationStates.has(entity)) continue;
        BossAnimationState& state = registry.bossAnimationStates.get(entity);
        const BossAnimationClip* clip = find_clip(state.active_clip);
        if (clip == nullptr) {
            continue;
        }

        const float duration_s = get_clip_duration_s(*clip);
        const float previous_time_s = state.clip_time_s;
        state.finished = false;

        if (clip->looping) {
            if (duration_s <= 0.f) {
                continue;
            }

            float next_time_s = previous_time_s + dt;
            if (next_time_s >= duration_s) {
                emit_keyframes_between(state, *clip, previous_time_s, duration_s);
                state.last_keyframe_index = -1;
                state.reached_keyframes.clear();
                state.pending_keyframe_events.clear();
                next_time_s = std::fmod(next_time_s, duration_s);
                emit_keyframes_between(state, *clip, 0.f, next_time_s);
            } else {
                emit_keyframes_between(state, *clip, previous_time_s, next_time_s);
            }
            state.clip_time_s = next_time_s;
        } else {
            const float next_time_s = previous_time_s + dt;
            emit_keyframes_between(state, *clip, previous_time_s, next_time_s);
            state.clip_time_s = next_time_s;

            if (duration_s > 0.f && state.clip_time_s >= duration_s) {
                state.clip_time_s = duration_s;
                state.finished = true;
            }
        }

        apply_current_texture(entity, state, *clip);
    }
}

void BossAnimationSystem::play_clip(Entity entity, BossAnimationClipId clip_id, bool restart)
{
    if (!registry.bossAnimationStates.has(entity)) {
        registry.bossAnimationStates.emplace(entity);
    }

    BossAnimationState& state = registry.bossAnimationStates.get(entity);
    if (restart || state.active_clip != clip_id) {
        state.active_clip = clip_id;
        state.clip_time_s = 0.f;
        state.frame_index = 0;
        state.last_keyframe_index = -1;
        state.finished = false;
        state.reached_keyframes.clear();
        state.pending_keyframe_events.clear();
    }

    const BossAnimationClip* clip = find_clip(clip_id);
    if (clip != nullptr) {
        apply_current_texture(entity, state, *clip);
    }
}

const BossAnimationClip* BossAnimationSystem::find_clip(BossAnimationClipId clip_id) const
{
    for (const BossAnimationClip& clip : clip_library) {
        if (clip.clip == clip_id) {
            return &clip;
        }
    }
    return nullptr;
}

BossAnimationClipId BossAnimationSystem::get_active_clip(Entity entity) const
{
    if (!registry.bossAnimationStates.has(entity)) {
        return BossAnimationClipId::Idle;
    }
    return registry.bossAnimationStates.get(entity).active_clip;
}

bool BossAnimationSystem::is_clip_finished(Entity entity) const
{
    return registry.bossAnimationStates.has(entity) &&
        registry.bossAnimationStates.get(entity).finished;
}

bool BossAnimationSystem::has_reached_keyframe(Entity entity, BossKeyframeId keyframe) const
{
    if (!registry.bossAnimationStates.has(entity)) {
        return false;
    }

    const BossAnimationState& state = registry.bossAnimationStates.get(entity);
    return std::find(state.reached_keyframes.begin(), state.reached_keyframes.end(), keyframe)
        != state.reached_keyframes.end();
}

bool BossAnimationSystem::consume_keyframe_event(Entity entity, BossKeyframeId keyframe)
{
    if (!registry.bossAnimationStates.has(entity)) {
        return false;
    }

    BossAnimationState& state = registry.bossAnimationStates.get(entity);
    auto it = std::find(state.pending_keyframe_events.begin(), state.pending_keyframe_events.end(), keyframe);
    if (it == state.pending_keyframe_events.end()) {
        return false;
    }

    state.pending_keyframe_events.erase(it);
    return true;
}

void BossAnimationSystem::register_father_idle_clip()
{
    register_clip(make_clip(BossAnimationClipId::Idle, {
        TEXTURE_ASSET_ID::BOSS_FATHER_IDLE_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_IDLE_2
    }, {
        {BossKeyframeId::LoopStart, 0.0f},
        {BossKeyframeId::IdleBreath, 0.55f}
    }, true));
}

void BossAnimationSystem::register_father_walk_clip()
{
    register_clip(make_clip(BossAnimationClipId::Walk, {
        TEXTURE_ASSET_ID::BOSS_FATHER_WALKING_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_WALKING_2
    }, {
        {BossKeyframeId::StepLeft, 0.0f},
        {BossKeyframeId::StepRight, 0.3f}
    }, true));
}

void BossAnimationSystem::register_father_slam_clip()
{
    register_clip(make_clip(BossAnimationClipId::Slam, {
        TEXTURE_ASSET_ID::BOSS_FATHER_SLAM_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_SLAM_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_SLAM_3,
        TEXTURE_ASSET_ID::BOSS_FATHER_SLAM_4,
        TEXTURE_ASSET_ID::BOSS_FATHER_SLAM_5
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::ArmRaisePeak, 0.35f},
        {BossKeyframeId::HitStart, 0.55f},
        {BossKeyframeId::HitEnd, 0.68f},
        {BossKeyframeId::RecoveryStart, 0.9f}
    }, false));
}

void BossAnimationSystem::register_father_double_combo_clip()
{
    register_clip(make_clip(BossAnimationClipId::DoubleCombo, {
        TEXTURE_ASSET_ID::BOSS_FATHER_DOUBLECOMBO_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_DOUBLECOMBO_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_DOUBLECOMBO_3,
        TEXTURE_ASSET_ID::BOSS_FATHER_DOUBLECOMBO_4,
        TEXTURE_ASSET_ID::BOSS_FATHER_DOUBLECOMBO_5,
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::FirstHitStart, 0.5f},
        {BossKeyframeId::FirstHitEnd, 0.6f},
        {BossKeyframeId::SecondWindup, 0.7f},
        {BossKeyframeId::SecondHitStart, 1.0f},
        {BossKeyframeId::SecondHitEnd, 1.2f},
        {BossKeyframeId::RecoveryStart, 1.5f}
    }, false));
}

void BossAnimationSystem::register_father_lunge_shove_clip()
{
    register_clip(make_clip(BossAnimationClipId::LungeShove, {
        TEXTURE_ASSET_ID::BOSS_FATHER_LUNGESHOVE_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_LUNGESHOVE_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_LUNGESHOVE_3
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::LungeStart, 0.5f},
        {BossKeyframeId::PushStart, 0.7f},
        {BossKeyframeId::PushEnd, 0.8f},
        {BossKeyframeId::RecoveryStart, 1.0f}
    }, false));
}

void BossAnimationSystem::register_father_turn_sweep_clip()
{
    register_clip(make_clip(BossAnimationClipId::TurnSweep, {
        TEXTURE_ASSET_ID::BOSS_FATHER_TURNSWEEP_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_TURNSWEEP_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_TURNSWEEP_3,
        TEXTURE_ASSET_ID::BOSS_FATHER_TURNSWEEP_4,
        TEXTURE_ASSET_ID::BOSS_FATHER_TURNSWEEP_5
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::TurnStart, 0.2f},
        {BossKeyframeId::SweepHitStart, 0.4f},
        {BossKeyframeId::SweepHitEnd, 0.7f},
        {BossKeyframeId::RecoveryStart, 0.9f}
    }, false));
}

void BossAnimationSystem::register_father_charge_rush_clip()
{
    register_clip(make_clip(BossAnimationClipId::ChargeRush, {
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSH_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSH_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSH_3
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::DashStart, 0.5f},
        {BossKeyframeId::DashEnd, 0.9f}
    }, false));
}

void BossAnimationSystem::register_father_charge_rush_impact_clip()
{
    register_clip(make_clip(BossAnimationClipId::ChargeRushImpact, {
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSHIMPACT_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSHIMPACT_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_CHARGERUSHIMPACT_3
    }, {
        {BossKeyframeId::ImpactStart, 0.0f},
        {BossKeyframeId::ImpactEnd, 0.18f},
        {BossKeyframeId::RecoveryStart, 0.44f}
    }, false));
}

void BossAnimationSystem::register_father_rapid_combo_clip()
{
    register_clip(make_clip(BossAnimationClipId::RapidCombo, {
        TEXTURE_ASSET_ID::BOSS_FATHER_RAPIDCOMBO_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_RAPIDCOMBO_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_RAPIDCOMBO_3,
        TEXTURE_ASSET_ID::BOSS_FATHER_RAPIDCOMBO_4
    }, {
        {BossKeyframeId::WindupStart, 0.0f},
        {BossKeyframeId::Hit1Start, 0.2f},
        {BossKeyframeId::Hit1End, 0.3f},
        {BossKeyframeId::Hit2Start, 0.4f},
        {BossKeyframeId::Hit2End, 0.5f},
        {BossKeyframeId::Hit3Start, 0.6f},
        {BossKeyframeId::Hit3End, 0.7f},
        {BossKeyframeId::Hit4Start, 0.8f},
        {BossKeyframeId::Hit4End, 0.9f},
        {BossKeyframeId::RecoveryStart, 1.2f}
    }, false));
}

void BossAnimationSystem::register_father_disabled_clip()
{
    register_clip(make_clip(BossAnimationClipId::Disabled, {
        TEXTURE_ASSET_ID::BOSS_FATHER_DISABLED
    }, {
        {BossKeyframeId::DownStart, 0.0f},
        {BossKeyframeId::DownHold, 0.5f}
    }, true));
}

void BossAnimationSystem::register_father_revive_clip()
{
    register_clip(make_clip(BossAnimationClipId::Revive, {
        TEXTURE_ASSET_ID::BOSS_FATHER_REVIVE_1,
        TEXTURE_ASSET_ID::BOSS_FATHER_REVIVE_2,
        TEXTURE_ASSET_ID::BOSS_FATHER_REVIVE_3
    }, {
        {BossKeyframeId::ReviveStart, 0.0f},
        {BossKeyframeId::RiseMid, 0.45f},
        {BossKeyframeId::ReviveEnd, 0.95f}
    }, false));
}

void BossAnimationSystem::register_core_idle_clip()
{
    register_clip(make_clip(BossAnimationClipId::CoreIdle, {
        TEXTURE_ASSET_ID::BOSS_SON_IDLE,
        TEXTURE_ASSET_ID::BOSS_SON_IDLE
    }, {
        {BossKeyframeId::LoopStart, 0.0f},
        {BossKeyframeId::Pulse, 0.6f}
    }, true));
}

void BossAnimationSystem::register_core_shielded_clip()
{
    register_clip(make_clip(BossAnimationClipId::CoreShielded, {
        TEXTURE_ASSET_ID::BOSS_SON_SHIELD,
        TEXTURE_ASSET_ID::BOSS_SON_SHIELD
    }, {
        {BossKeyframeId::ShieldedStart, 0.0f},
        {BossKeyframeId::ShieldedPulse, 0.4f}
    }, true));
}

void BossAnimationSystem::register_core_exposed_clip()
{
    register_clip(make_clip(BossAnimationClipId::CoreExposed, {
        TEXTURE_ASSET_ID::BOSS_SON_EXPOSED,
        TEXTURE_ASSET_ID::BOSS_SON_EXPOSED,
        TEXTURE_ASSET_ID::BOSS_SON_EXPOSED
    }, {
        {BossKeyframeId::ExposedOpen, 0.0f},
        {BossKeyframeId::WeakpointOpen, 0.24f},
        {BossKeyframeId::ExposedPulse, 0.8f}
    }, true));
}

void BossAnimationSystem::register_core_terminal_clip()
{
    register_clip(make_clip(BossAnimationClipId::CoreTerminal, {
        TEXTURE_ASSET_ID::BOSS_SON_TERMINAL,
        TEXTURE_ASSET_ID::BOSS_SON_TERMINAL
    }, {
        {BossKeyframeId::TerminalIdle, 0.0f},
        {BossKeyframeId::TerminalPulse, 0.5f}
    }, true));
}

void BossAnimationSystem::register_clip(const BossAnimationClip& clip)
{
    for (BossAnimationClip& existing : clip_library) {
        if (existing.clip == clip.clip) {
            existing = clip;
            return;
        }
    }
    clip_library.push_back(clip);
}

float BossAnimationSystem::get_clip_duration_s(const BossAnimationClip& clip) const
{
    if (clip.keyframes.empty()) {
        return 0.f;
    }

    if (clip.keyframes.size() == 1) {
        return clip.keyframes.back().time_s + 0.1f;
    }

    const float last_time = clip.keyframes.back().time_s;
    const float prev_time = clip.keyframes[clip.keyframes.size() - 2].time_s;
    const float tail_duration = std::max(0.05f, last_time - prev_time);
    return last_time + tail_duration;
}

void BossAnimationSystem::emit_keyframes_between(
    BossAnimationState& state,
    const BossAnimationClip& clip,
    float start_time_s,
    float end_time_s)
{
    if (clip.keyframes.empty()) {
        return;
    }

    for (int i = state.last_keyframe_index + 1; i < (int)clip.keyframes.size(); ++i) {
        const BossAnimationKeyframe& keyframe = clip.keyframes[i];
        if (keyframe.time_s > end_time_s) {
            break;
        }
        if (keyframe.time_s >= start_time_s) {
            state.last_keyframe_index = i;
            state.reached_keyframes.push_back(keyframe.id);
            state.pending_keyframe_events.push_back(keyframe.id);
        }
    }
}

void BossAnimationSystem::apply_current_texture(
    Entity entity,
    BossAnimationState& state,
    const BossAnimationClip& clip)
{
    if (clip.textures.empty() || !registry.renderRequests.has(entity)) {
        return;
    }

    int texture_index = 0;
    if (!clip.keyframes.empty()) {
        texture_index = std::clamp(state.last_keyframe_index, 0, (int)clip.textures.size() - 1);
    }

    state.frame_index = texture_index;
    registry.renderRequests.get(entity).used_texture = clip.textures[texture_index];
}
