cmake_minimum_required(VERSION 3.1)

project(run_game)

# use C++17
set (CMAKE_CXX_STANDARD 17)

option(ENABLE_ASAN "Enable AddressSanitizer and LeakSanitizer" OFF)

if (ENABLE_ASAN)
    message(STATUS "AddressSanitizer enabled")
    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        add_compile_options(-fsanitize=address,leak -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address,leak -fno-omit-frame-pointer -g)
    endif()
endif()

# nice hierarchichal structure in MSVC
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# detect OS
if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    set(IS_OS_MAC 1)
elseif (${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    set(IS_OS_LINUX 1)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    set(IS_OS_WINDOWS 1)
else()
    message(FATAL_ERROR "OS ${CMAKE_SYSTEM_NAME} was not recognized")
endif()

# Generate the shader folder location to the header
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp.in" "${CMAKE_CURRENT_SOURCE_DIR}/ext/project_path.hpp")

# Collect source files
file(GLOB_RECURSE SOURCE_FILES
    src/main.cpp
    src/engine/*.cpp
    src/engine/*.hpp
    src/engine/*/*.cpp
    src/engine/*/*.hpp
    src/game/*.cpp
    src/game/*.hpp
)

# FreeType 
set(FREETYPE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ext/freetype-2.14.0)
if(EXISTS ${FREETYPE_DIR}/CMakeLists.txt)
    set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
    set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
    add_subdirectory(${FREETYPE_DIR} ${CMAKE_BINARY_DIR}/freetype)
    set(FREETYPE_INCLUDE_DIRS ${FREETYPE_DIR}/include)
    set(FREETYPE_LIBRARIES freetype)
    message(STATUS "Using local FreeType from ext/freetype")
else()
    include(FindPkgConfig)
    pkg_check_modules(FREETYPE REQUIRED freetype2)
    message(STATUS "Using system FreeType")
endif()
include_directories(${FREETYPE_INCLUDE_DIRS})

# external libraries will be installed into /usr/local/include and /usr/local/lib
if (IS_OS_MAC)
    include_directories(/usr/local/include)
    link_directories(/usr/local/lib)
    # M-series Mac's
    include_directories(/opt/homebrew/include)
    link_directories(/opt/homebrew/lib)
endif()

add_executable(${PROJECT_NAME} ${SOURCE_FILES}
        src/game/item.hpp
        src/game/crosshair_system.cpp
        src/game/hipshot_system.cpp
        src/game/hipshot_system.hpp
        src/game/aim_system.cpp
        src/game/save_system.cpp
        src/game/save_system.hpp
        src/game/ui_system.cpp
        src/game/backpack_system.cpp
        src/game/item_insepct_system.cpp
        src/game/item_insepct_system.hpp
        src/game/trading_system.cpp
        src/game/trading_system.hpp
        src/game/pollution_system.cpp
        src/game/base_system.cpp
        src/game/skill_q_system.cpp
        src/game/item_insepct_system.cpp
        src/game/item.cpp
        src/game/container_break_system.cpp
        src/game/boss_system.cpp
        src/game/boss_system.hpp
        src/game/boss_animation_system.cpp
        src/game/boss_animation_system.hpp
        src/game/talisman_system.cpp
        src/game/talisman_system.hpp
        src/game/yingxuan_skill_e_system.cpp
        src/game/yingxuan_skill_e_system.hpp
        src/game/yingxuan_skill_q_system.cpp
        src/game/yingxuan_skill_q_system.hpp
        src/game/hud_system.cpp
        src/game/bgm_system.cpp
)
target_include_directories(${PROJECT_NAME} PUBLIC src/)

# Added this so policy CMP0065 doesn't scream
set_target_properties(${PROJECT_NAME} PROPERTIES ENABLE_EXPORTS 0)

# External header-only libraries in the ext/
target_include_directories(${PROJECT_NAME} PUBLIC ext/stb_image/)
target_include_directories(${PROJECT_NAME} PUBLIC ext/gl3w)

target_include_directories(${PROJECT_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/ext/json/include
)

# Find OpenGL
find_package(OpenGL REQUIRED)

if (OPENGL_FOUND)
   target_include_directories(${PROJECT_NAME} PUBLIC ${OPENGL_INCLUDE_DIR})
   target_link_libraries(${PROJECT_NAME} PUBLIC ${OPENGL_gl_LIBRARY})
endif()

set(glm_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ext/glm/cmake/glm)
find_package(glm REQUIRED)

# glfw, sdl
if (IS_OS_LINUX OR IS_OS_MAC)
    find_package(PkgConfig REQUIRED)

    pkg_search_module(GLFW REQUIRED glfw3)
    pkg_search_module(SDL2 REQUIRED sdl2)
    pkg_search_module(SDL2MIXER REQUIRED SDL2_mixer)

    if (IS_OS_MAC)
       find_library(COCOA_LIBRARY Cocoa)
       find_library(CF_LIBRARY CoreFoundation)
       target_link_libraries(${PROJECT_NAME} PUBLIC ${COCOA_LIBRARY} ${CF_LIBRARY})
    endif()

    target_compile_options(${PROJECT_NAME} PUBLIC "-Wall")
elseif (IS_OS_WINDOWS)
    set(GLFW_FOUND TRUE)
    set(SDL2_FOUND TRUE)

    set(GLFW_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/include")
    set(SDL2_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/include/SDL")

    set(GLFW_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/lib/glfw3dll-x64.lib")
    set(SDL2_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2-x64.lib")
    set(SDL2MIXER_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2_mixer-x64.lib")

    set(GLFW_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/glfw/lib/glfw3-x64.dll")
    set(SDL_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2-x64.dll")
    set(SDLMIXER_DLL "${CMAKE_CURRENT_SOURCE_DIR}/ext/sdl/lib/SDL2_mixer-x64.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${GLFW_DLL}"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/glfw3.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL_DLL}"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/SDL2.dll")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDLMIXER_DLL}"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/SDL2_mixer.dll")

    add_compile_options(/w4)
    add_compile_options(/we4715)
    add_compile_options(/EHsc)
    add_compile_options(/we4239)
endif()

if (NOT GLFW_FOUND OR NOT SDL2_FOUND)
    if (NOT GLFW_FOUND)
        message(FATAL_ERROR "Can't find GLFW." )
    else ()
        message(FATAL_ERROR "Can't find SDL." )
    endif()
endif()

target_include_directories(${PROJECT_NAME} PUBLIC ${GLFW_INCLUDE_DIRS})
target_include_directories(${PROJECT_NAME} PUBLIC ${SDL2_INCLUDE_DIRS})

target_link_libraries(${PROJECT_NAME} PUBLIC ${GLFW_LIBRARIES} ${SDL2_LIBRARIES} ${SDL2MIXER_LIBRARIES} glm::glm ${FREETYPE_LIBRARIES})

if(IS_OS_LINUX)
    target_link_libraries(${PROJECT_NAME} PUBLIC glfw ${CMAKE_DL_LIBS})
endif()
