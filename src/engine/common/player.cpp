#include "player.hpp"
#include <algorithm>
#include <iostream>

namespace {

bool is_fence_texture(TEXTURE_ASSET_ID tex)
{
    const int texture_id = static_cast<int>(tex);
    return texture_id >= static_cast<int>(TEXTURE_ASSET_ID::PLAYER_FENCE_STANDING) &&
           texture_id <= static_cast<int>(TEXTURE_ASSET_ID::PLAYER_FENCE_BREAK_CONTAINER);
}

bool is_yingxuan_texture(TEXTURE_ASSET_ID tex)
{
    const int texture_id = static_cast<int>(tex);
    return texture_id >= static_cast<int>(TEXTURE_ASSET_ID::PLAYER_YINGXUAN_STANDING) &&
           texture_id <= static_cast<int>(TEXTURE_ASSET_ID::PLAYER_YINGXUAN_BREAK_CONTAINER);
}

vec2 get_fence_square_scale()
{
    return {MOTION_SCALE_FENCE_SQUARE, MOTION_SCALE_FENCE_SQUARE};
}

vec2 get_yingxuan_square_scale()
{
    return {MOTION_SCALE_YINGXUAN_SQUARE, MOTION_SCALE_YINGXUAN_SQUARE};
}

} // namespace


TexturePixelSize get_player_texture_pixel_size(TEXTURE_ASSET_ID tex)
{
    switch (tex)
    {
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_STANDING:         return { 24, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_RUNNING_1:        return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_RUNNING_2:        return { 40, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_RUNNING_3:        return { 39, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_AIMING:           return { 42, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_WALKING_AIMING_1: return { 44, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_WALKING_AIMING_2: return { 45, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_WALKING_AIMING_3: return { 43, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ATTACKED:         return { 41, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_JUMP:             return { 35, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_DODGE:            return { 64, 60 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_EXECUTION:        return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_E_SKILL_1:        return { 24, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_E_SKILL_2:        return { 24, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_E_SKILL_3:        return { 24, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ELTIMATE_SKILL_1: return { 31, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ELTIMATE_SKILL_2: return { 37, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ELTIMATE_SKILL_3: return { 58, 64 };
        case TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_E_SKILL_4:        return { 24, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_STANDING: return { 36, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_1: return { 44, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_2: return { 35, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_3: return { 33, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_4: return { 37, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_5: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_6: return { 34, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_7: return { 39, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_PISTOL: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_1: return { 74, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_2: return { 73, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_3: return { 79, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_4: return { 76, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_SHOTGUN: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_SHOTGUN_1: return { 71, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_SHOTGUN_2: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_SHOTGUN_3: return { 70, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_SHOTGUN_4: return { 68, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_MAGNUM: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_MAGNUM_1: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_MAGNUM_2: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_MAGNUM_3: return { 69, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_MAGNUM_4: return { 67, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_ATTACKED: return { 52, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_DODGE: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_JUMP: return { 36, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_EXECUTION: return { 64, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_1: return { 40, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_2: return { 40, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_3: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_4: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_5: return { 38, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_ULTIMATE_SKILL_1: return { 41, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_ULTIMATE_SKILL_2: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_ULTIMATE_SKILL_3: return { 54, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_RELOADING_1: return { 28, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RELOADING_2: return { 30, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_RELOADING_3: return { 33, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING: return { 64, 64 };

        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_1: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_2: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_3: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_4: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_5: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_6: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_FENCE_BREAK_CONTAINER: return { 64, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_STANDING: return { 36, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_1: return { 44, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_2: return { 35, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_3: return { 33, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_4: return { 37, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_5: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_6: return { 34, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_7: return { 39, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_AIMING_PISTOL: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_PISTOL_1: return { 74, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_PISTOL_2: return { 73, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_PISTOL_3: return { 79, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_PISTOL_4: return { 76, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_AIMING_SHOTGUN: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_SHOTGUN_1: return { 71, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_SHOTGUN_2: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_SHOTGUN_3: return { 70, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_SHOTGUN_4: return { 68, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_AIMING_MAGNUM: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_MAGNUM_1: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_MAGNUM_2: return { 72, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_MAGNUM_3: return { 69, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_WALKING_AIMING_MAGNUM_4: return { 67, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ATTACKED: return { 52, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_DODGE: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_DODGE_2: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_DODGE_3: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_DODGE_4: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_JUMP: return { 36, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_1: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_2: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_3: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_4: return { 64, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_5: return { 64, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_1: return { 40, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_2: return { 40, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_3: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_4: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_5: return { 38, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ULTIMATE_SKILL_1: return { 41, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ULTIMATE_SKILL_2: return { 38, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ULTIMATE_SKILL_3: return { 54, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RELOADING_1: return { 28, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RELOADING_2: return { 30, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RELOADING_3: return { 33, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RELOADING_4: return { 33, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING: return { 64, 64 };

        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_1: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_2: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_3: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_4: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_5: return { 63, 64 };
        case TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING_RUNNING_6: return { 63, 64 };

        default:                                                  return { 24, 64 };
    }
}

vec2 get_player_scale_from_texture(TEXTURE_ASSET_ID tex)
{
    if (is_fence_texture(tex)) {
        return get_fence_square_scale();
    }
    if (is_yingxuan_texture(tex)) {
        return get_yingxuan_square_scale();
    }

    TexturePixelSize base = get_player_texture_pixel_size(TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_STANDING);
    TexturePixelSize cur  = get_player_texture_pixel_size(tex);

    float sx = MOTION_SCALE_X_PROTOTYPE * (static_cast<float>(cur.w) / static_cast<float>(base.w));
    float sy = MOTION_SCALE_Y_PROTOTYPE * (static_cast<float>(cur.h) / static_cast<float>(base.h));

    return { sx, sy };
}

TEXTURE_ASSET_ID get_character_texture(CharacterType type, CharacterAnimState state, int frame)
{
    return get_character_texture(type, state, PrecisionWeaponType::Pistol, frame);
}

TEXTURE_ASSET_ID get_character_texture(CharacterType type, CharacterAnimState state, PrecisionWeaponType weapon, int frame)
{
    switch (type)
    {
    case CharacterType::Prototype:
        switch (state)
        {
        case CharacterAnimState::Head: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_HEAD;
        case CharacterAnimState::Standing: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_STANDING;
        case CharacterAnimState::Running:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_RUNNING_1 + std::clamp(frame, 0, 6));
        case CharacterAnimState::Jump: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_JUMP;
        case CharacterAnimState::Dodge: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_DODGE;
        case CharacterAnimState::Attacked: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ATTACKED;
        case CharacterAnimState::Aiming: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_AIMING;
        case CharacterAnimState::WalkingAiming:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_WALKING_AIMING_1 + std::clamp(frame, 0, 2));
        case CharacterAnimState::Execution: return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_EXECUTION;
        case CharacterAnimState::ESkill:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_E_SKILL_1 + std::clamp(frame, 0, 3));
        case CharacterAnimState::QSkill: 
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_ELTIMATE_SKILL_1 + std::clamp(frame, 0, 2));
        }
        break;

    case CharacterType::Fence:
        switch (state)
        {
        case CharacterAnimState::Head: return TEXTURE_ASSET_ID::PLAYER_FENCE_HEAD;
        case CharacterAnimState::Standing: return TEXTURE_ASSET_ID::PLAYER_FENCE_STANDING;
        case CharacterAnimState::Running:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_RUNNING_1 + std::clamp(frame, 0, 6));
        case CharacterAnimState::Jump: return TEXTURE_ASSET_ID::PLAYER_FENCE_JUMP;
        case CharacterAnimState::Dodge: return TEXTURE_ASSET_ID::PLAYER_FENCE_DODGE;
        case CharacterAnimState::Attacked: return TEXTURE_ASSET_ID::PLAYER_FENCE_ATTACKED;

        case CharacterAnimState::Aiming:
            switch (weapon) {
                case PrecisionWeaponType::Shotgun: return TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_SHOTGUN;
                case PrecisionWeaponType::Magnum:  return TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_MAGNUM;
                case PrecisionWeaponType::Pistol: return TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_PISTOL;
                default:                           return TEXTURE_ASSET_ID::PLAYER_FENCE_AIMING_PISTOL;
            }

        case CharacterAnimState::WalkingAiming:
            switch (weapon) {
                case PrecisionWeaponType::Shotgun:
                    return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_SHOTGUN_1 + std::clamp(frame, 0, 3));
                case PrecisionWeaponType::Magnum:
                    return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_MAGNUM_1 + std::clamp(frame, 0, 3));
                case PrecisionWeaponType::Pistol:
                    return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_1 + std::clamp(frame, 0, 3));
                default:
                    return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_WALKING_AIMING_PISTOL_1 + std::clamp(frame, 0, 3));
            }
        
        case CharacterAnimState::Execution: return TEXTURE_ASSET_ID::PLAYER_FENCE_EXECUTION;
        case CharacterAnimState::ContainerBreak: return TEXTURE_ASSET_ID::PLAYER_FENCE_BREAK_CONTAINER;
        case CharacterAnimState::ESkill: 
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_E_SKILL_1 + std::clamp(frame, 0, 3));
        case CharacterAnimState::QSkill:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_ULTIMATE_SKILL_1 + std::clamp(frame, 0, 2));
        case CharacterAnimState::Shooting:
            return TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING;
        case CharacterAnimState::ShootingRunning:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_SHOOTING_RUNNING_1 + std::clamp(frame, 0, 5));
        case CharacterAnimState::Reloading:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_FENCE_RELOADING_1 + std::clamp(frame, 0, 2));
        }
        break;

    case CharacterType::Yingxuan:
        switch (state)
        {
        case CharacterAnimState::Head: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_HEAD;
        case CharacterAnimState::Standing: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_STANDING;
        case CharacterAnimState::Running:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RUNNING_1 + std::clamp(frame, 0, 3));
        case CharacterAnimState::Jump: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_JUMP;
        case CharacterAnimState::Dodge:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_DODGE + std::clamp(frame, 0, 3));
        case CharacterAnimState::Attacked: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ATTACKED;
        case CharacterAnimState::Aiming: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING;
        case CharacterAnimState::WalkingAiming: return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING;
        case CharacterAnimState::Execution:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_EXECUTION_1 + std::clamp(frame, 0, 4));
        case CharacterAnimState::ESkill:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_E_SKILL_1 + std::clamp(frame, 0, 3));
        case CharacterAnimState::QSkill:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_ULTIMATE_SKILL_1 + std::clamp(frame, 0, 2));
        case CharacterAnimState::Shooting:
            return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING;
        case CharacterAnimState::ShootingRunning:
            return TEXTURE_ASSET_ID::PLAYER_YINGXUAN_SHOOTING;
        case CharacterAnimState::Reloading:
            return static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::PLAYER_YINGXUAN_RELOADING_1 + std::clamp(frame, 0, 3));
        }
        break;
    }

    return TEXTURE_ASSET_ID::PLAYER_PROTOTYPE_STANDING;
}

vec2 get_character_base_scale(CharacterType type, CharacterAnimState state, int frame)
{
    return get_character_base_scale(type, state, PrecisionWeaponType::Pistol, frame);
}


vec2 get_character_base_scale(CharacterType type, CharacterAnimState state, PrecisionWeaponType weapon, int frame)
{
    if (type == CharacterType::Fence) {
        return get_fence_square_scale();
    }
    if (type == CharacterType::Yingxuan) {
        return get_yingxuan_square_scale();
    }

    return get_player_scale_from_texture(get_character_texture(type, state, weapon, frame));
}
