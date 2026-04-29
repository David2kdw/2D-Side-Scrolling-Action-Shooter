#pragma once

// stlib
#include <fstream>
#include <string>
#include <tuple>
#include <vector>

// glfw (OpenGL)
#define NOMINMAX
#include <gl3w.h>
#include <GLFW/glfw3.h>

// GLM - math library
#include <glm/vec2.hpp>
#include <glm/ext/vector_int2.hpp>
#include <glm/vec3.hpp>
#include <glm/mat3x3.hpp>
using namespace glm;

#include "engine/ecs/tiny_ecs.hpp"
#include "engine/render/render_types.hpp"
#include "game/components.hpp"

// PLAYER PROTOTYPE
const int MAGIC_CAPACITY_PROTOTYPE = 30;
const float SHOT_CD_PROTOTYPE = 120.f;
const float PRECISION_SHOT_CD_PROTOTYPE = 500.f;
const float RELOAD_CD_PROTOTYPE = 1000.f;
const float RELOAD_CD_YINGXUAN_MULTIPLIER = 0.9f;

const float MOTION_SCALE_X_PROTOTYPE = 38.4f;
const float MOTION_SCALE_Y_PROTOTYPE = 112.6f;
const float MOTION_SCALE_FENCE_SQUARE = 112.6f;
const float MOTION_SCALE_YINGXUAN_SQUARE = 112.6f;
const float HITBOX_SCALE_X_PROTOTYPE = 38.4f;
const float HITBOX_SCALE_Y_PROTOTYPE = 112.6f;

const float DODGE_DURATION_MS  = 220.f;
const float DODGE_COOLDOWN = 600.f;
const float DODGE_SPEED = 900.f;
const float DODGE_INVINCIBLE_MS = 140.f;

struct TexturePixelSize {
    float w;
    float h;
};

enum class CharacterAnimState {
    Standing,
    Running,
    Jump,
    Dodge,
    Attacked,
    Aiming,
    WalkingAiming,
    Execution,
    ContainerBreak,
    ESkill,
    QSkill,
    Shooting,
    Reloading,
    Head,
    ShootingRunning
};

TEXTURE_ASSET_ID get_character_texture(CharacterType type, CharacterAnimState state, int frame = 0);
TEXTURE_ASSET_ID get_character_texture(CharacterType type, CharacterAnimState state, PrecisionWeaponType weapon, int frame = 0);

vec2 get_character_base_scale(CharacterType type, CharacterAnimState state, int frame = 0);
vec2 get_character_base_scale(CharacterType type, CharacterAnimState state, PrecisionWeaponType weapon, int frame = 0);

vec2 get_player_scale_from_texture(TEXTURE_ASSET_ID tex);

TexturePixelSize get_player_texture_pixel_size(TEXTURE_ASSET_ID tex);


