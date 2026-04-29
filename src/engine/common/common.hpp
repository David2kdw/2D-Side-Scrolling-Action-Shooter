#pragma once

// stlib
#include <filesystem>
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

// Path utilities
#include "../../../ext/project_path.hpp"

inline std::string project_path(const std::string& relative = "") {
    std::filesystem::path root(PROJECT_SOURCE_DIR);
    if (relative.empty()) {
        return root.generic_string();
    }
    return (root / relative).generic_string();
}
inline std::string data_path() { return project_path("data"); };
inline std::string shader_path(const std::string& name) { return project_path("shaders/" + name); };
inline std::string textures_path(const std::string& name) { return project_path("data/textures/" + name); };
inline std::string backgrounds_path(const std::string& name) { return project_path("data/backgrounds/" + name); };
inline std::string audio_path(const std::string& name) { return project_path("data/audio/" + name); };
inline std::string mesh_path(const std::string& name) { return project_path("data/meshes/" + name); };

inline int WINDOW_WIDTH_PX = 1000;
inline int WINDOW_HEIGHT_PX = 600;
inline int SCREEN_WIDTH_PX = WINDOW_WIDTH_PX;
inline int SCREEN_HEIGHT_PX = WINDOW_HEIGHT_PX;

const int GRID_CELL_WIDTH_PX = 60;
const int GRID_CELL_HEIGHT_PX = 60;

const float PLAYER_SPEED = 300.0f;
const float PLAYER_JUMP_FORCE = 500.0f;
const float GRAVITY = 1200.0f;
inline float GROUND_Y = WINDOW_HEIGHT_PX - 60.0f;

const float PLATFORM_TILE_SIZE = 50.0f;

const float INVADER_BB_WIDTH = 60.f;
const float INVADER_BB_HEIGHT = 60.f;
const float TOWER_BB_WIDTH = 60.f;
const float TOWER_BB_HEIGHT = 60.f;

const float PLAYER_INIT_DAMAGE = 50.f;
const float PLAYER_INIT_HEALTH = 100.f;

const float PLAYER_HEALING = 15.f;

const float EPS = 0.001f;

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

struct Transform {
    mat3 mat = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f}, { 0.f, 0.f, 1.f} };
    void scale(vec2 scale);
    void rotate(float radians);
    void translate(vec2 offset);
};

bool gl_has_errors();
