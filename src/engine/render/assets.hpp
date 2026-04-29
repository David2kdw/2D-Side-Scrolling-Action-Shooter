#pragma once
#include "engine/render/render_types.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <utility>

constexpr std::size_t mesh_path_count = 1;

extern const std::array<std::string, texture_count> texture_paths;
extern const std::array<std::string, effect_count> effect_paths;
extern const std::array<std::pair<GEOMETRY_BUFFER_ID, std::string>, mesh_path_count> mesh_paths;
