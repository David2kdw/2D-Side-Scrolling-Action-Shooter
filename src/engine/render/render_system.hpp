#pragma once

#include <array>
#include <utility>

#include "engine/common/common.hpp"
#include "engine/render/assets.hpp"
#include "engine/render/render_types.hpp"
#include "engine/ecs/tiny_ecs.hpp"
#include "engine/render/text_renderer.hpp"

enum class GAME_SCREEN_ID;

// This code is from A1

// System responsible for setting up OpenGL and for rendering all the entities
class RenderSystem {
    /**
     * The following arrays store the assets the game will use. They are loaded
     * at initialization and are assumed to not be modified by the render loop.
     *
     *, and organized by the type of asset.
     *
     * typedefs:
     *   std::array<GLuint, texture_count> = texture_gl_handles;
     *   std::array<GLuint, effect_count> = effect_gl_handles;
     *   std::array<std::pair<GEOMETRY_BUFFER_ID, std::string>, 2> = mesh_paths;
     */

    std::array<GLuint, texture_count> texture_gl_handles;
    std::array<ivec2, texture_count> texture_dimensions;
    std::array<GLuint, effect_count> effects;
    std::array<GLuint, geometry_count> vertex_buffers;
    std::array<GLuint, geometry_count> index_buffers;
    std::array<Mesh, geometry_count> meshes;

    // Initialize and load all assets
    void initializeGlTextures();

    void initializeGlEffects();

    void initializeGlMeshes();

    void initializeGlGeometryBuffers();

    bool initScreenTexture();

    // for binding VBO and IBO
    template<class T>
    void bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

public:
    RenderSystem();

    // Free allocated resources
    ~RenderSystem();

    // Initialize the window
    bool init(GLFWwindow *window);

    // Draw all entities
    //void draw();
    void draw(GAME_SCREEN_ID current_screen);

    // Get reference to a mesh
    Mesh &getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int) id]; }

    // Get texture dimensions
    ivec2 getTextureDimensions(TEXTURE_ASSET_ID id) { return texture_dimensions[(int) id]; }

    void set_camera(vec2 top_left) { camera_top_left = top_left; }

    void renderText(std::string text, float x, float y, float size, vec3 color) {
        text_renderer.renderText(text, x, y, size, color);
    }

    float measureTextWidth(const std::string& text, float size) const {
        return TextRenderer::measureLoadedTextWidth(text, size);
    }

    void drawScreenSprite(TEXTURE_ASSET_ID texture, vec2 position, vec2 size,
                          vec3 color = vec3(1.f), float angle = 0.f);

    void set_fps_value(float fps) 
    { 
        displayed_fps = fps; 
    }

    void toggle_fps_counter() 
    { 
        show_fps_counter = !show_fps_counter; 
    }

    bool is_fps_counter_visible() const 
    { 
        return show_fps_counter; 
    }

private:
    // Internal drawing functions
    void drawTexturedMesh(Entity entity, const mat3 &projection);
    void drawSprite(TEXTURE_ASSET_ID texture, vec2 position, vec2 size,
                    float angle, const mat3& projection, vec3 color);

    void drawToScreen();

    vec2 camera_top_left = {0.f, 0.f};

    mat3 createProjectionMatrix(vec2 top_left);

    // Window handle
    GLFWwindow *window;

    // Screen texture handles
    GLuint frame_buffer;
    GLuint off_screen_render_buffer_color;
    GLuint off_screen_render_buffer_depth;

    Entity screen_state_entity;

    GLuint main_vao;

    TextRenderer text_renderer;
    bool show_fps_counter = true;
    float displayed_fps = 0.f;
};

// Helper function for shader loading
bool loadEffectFromFile(const std::string &vs_path, const std::string &fs_path, GLuint &out_program);
