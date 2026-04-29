// internal
#include "engine/render/render_system.hpp"
#include "game/hud_system.hpp"
#include "game/registry.hpp"
#include <iostream>
#include <glm/trigonometric.hpp>
#include <cstdio>

// This code is from A1

namespace {
HUDSystem combat_hud_system;
}


RenderSystem::RenderSystem()
{
}

void RenderSystem::drawSprite(TEXTURE_ASSET_ID texture, vec2 position, vec2 size,
                              float angle, const mat3& projection, vec3 color)
{
    Transform transform;
    transform.translate(position);
    transform.scale(size);
    transform.rotate(glm::radians(angle));

    const GLuint program = effects[(GLuint)EFFECT_ASSET_ID::TEXTURED];
    glUseProgram(program);
    gl_has_errors();

    glBindVertexArray(main_vao);
    gl_has_errors();

    const GLuint vbo = vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
    const GLuint ibo = index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    gl_has_errors();

    GLint in_position_loc = glGetAttribLocation(program, "in_position");
    GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
    gl_has_errors();
    assert(in_texcoord_loc >= 0);

    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
                          sizeof(TexturedVertex), (void*)0);
    gl_has_errors();

    glEnableVertexAttribArray(in_texcoord_loc);
    glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE,
                          sizeof(TexturedVertex), (void*)sizeof(vec3));

    glActiveTexture(GL_TEXTURE0);
    gl_has_errors();
    glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)texture]);
    gl_has_errors();

    GLint color_uloc = glGetUniformLocation(program, "fcolor");
    glUniform3fv(color_uloc, 1, (float*)&color);
    gl_has_errors();

    GLint size_bytes = 0;
    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size_bytes);
    gl_has_errors();

    const GLsizei num_indices = size_bytes / sizeof(uint16_t);

    GLuint transform_loc = glGetUniformLocation(program, "transform");
    glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
    gl_has_errors();

    GLuint projection_loc = glGetUniformLocation(program, "projection");
    glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
    gl_has_errors();

    glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

void RenderSystem::drawScreenSprite(TEXTURE_ASSET_ID texture, vec2 position, vec2 size,
                                    vec3 color, float angle)
{
    drawSprite(texture, position, size, angle, createProjectionMatrix({0.f, 0.f}), color);
}

void RenderSystem::drawTexturedMesh(Entity entity, const mat3& projection)
{
    if (!registry.motions.has(entity) || !registry.renderRequests.has(entity)) {
        return;
    }

    Motion& motion = registry.motions.get(entity);
    Transform transform;
    transform.translate(motion.position);
    transform.scale(motion.scale);
    transform.rotate(glm::radians(motion.angle));

    const RenderRequest& render_request = registry.renderRequests.get(entity);

    const GLuint used_effect_enum = (GLuint)render_request.used_effect;
    if (used_effect_enum >= effects.size() ||
        used_effect_enum == (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT) {
        return;
    }
    const GLuint program = (GLuint)effects[used_effect_enum];

    // Setting shaders
    glUseProgram(program);
    gl_has_errors();

    const GLuint used_geometry_enum = (GLuint)render_request.used_geometry;
    if (used_geometry_enum >= vertex_buffers.size() ||
        used_geometry_enum >= index_buffers.size() ||
        render_request.used_geometry == GEOMETRY_BUFFER_ID::GEOMETRY_COUNT) {
        return;
    }
    const GLuint vbo = vertex_buffers[used_geometry_enum];
    const GLuint ibo = index_buffers[used_geometry_enum];

    // Setting vertex and index buffers
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    gl_has_errors();

    const bool uses_sprite_attributes =
        render_request.used_effect == EFFECT_ASSET_ID::TEXTURED ||
        render_request.used_effect == EFFECT_ASSET_ID::YINGXUAN_AIM_PARTICLE ||
        render_request.used_effect == EFFECT_ASSET_ID::PROJECTILE_PIXEL_TRAIL;

    // texture-mapped entities
    if (uses_sprite_attributes)
    {
        GLint in_position_loc = glGetAttribLocation(program, "in_position");
        GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
        gl_has_errors();
        assert(in_texcoord_loc >= 0);

        glEnableVertexAttribArray(in_position_loc);
        glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
                              sizeof(TexturedVertex), (void*)0);
        gl_has_errors();

        glEnableVertexAttribArray(in_texcoord_loc);
        glVertexAttribPointer(
            in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
            (void*)sizeof(vec3));

        if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED) {
            // Enabling and binding texture to slot 0
            glActiveTexture(GL_TEXTURE0);
            gl_has_errors();

            const GLuint used_texture_enum = (GLuint)render_request.used_texture;
            if (used_texture_enum >= texture_gl_handles.size()) {
                return;
            }
            GLuint texture_id = texture_gl_handles[used_texture_enum];

            glBindTexture(GL_TEXTURE_2D, texture_id);
            gl_has_errors();
        }
    }
    // .obj entities
    else if (render_request.used_effect == EFFECT_ASSET_ID::CHICKEN || 
             render_request.used_effect == EFFECT_ASSET_ID::EGG)
    {
        GLint in_position_loc = glGetAttribLocation(program, "in_position");
        GLint in_color_loc = glGetAttribLocation(program, "in_color");
        gl_has_errors();

        glEnableVertexAttribArray(in_position_loc);
        glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
                              sizeof(ColoredVertex), (void*)0);
        gl_has_errors();

        glEnableVertexAttribArray(in_color_loc);
        glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE,
                              sizeof(ColoredVertex), (void*)sizeof(vec3));
        gl_has_errors();
    }
    else
    {
        assert(false && "Type of render request not supported");
    }

    // Getting uniform locations for glUniform* calls
    GLint color_uloc = glGetUniformLocation(program, "fcolor");
    vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);

    //interration 
    if (registry.interactable.has(entity) && !registry.tutorialTriggers.has(entity)) {
        Interactable& interactable = registry.interactable.get(entity);
        if (interactable.in_range) 
        {
            color = vec3( 1.0f, 1.0f, 0.8f); //light yellow

            if (registry.evacuationExit.has(entity)) 
            {
                EvacuationExit& exit = registry.evacuationExit.get(entity);
                if (exit.is_active) 
                {
                    float p = 0.5f + 0.5f +sin((float)glfwGetTime() * 10.0f);
                    color =  vec3( 1.0f, 0.5f * p , 0.5f * p);
                } else if (exit.is_complete) 
                {
                    color = vec3(0.5f, 1.0f , 0.5f);
                }
            }
        } 
    }

    glUniform3fv(color_uloc, 1, (float*)&color);
    gl_has_errors();

    // Get number of indices from index buffer
    GLint size = 0;
    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
    gl_has_errors();

    GLsizei num_indices = size / sizeof(uint16_t);

    GLint currProgram;
    glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
    
    // Setting uniform values to the currently bound program
    GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
    glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
    gl_has_errors();

    GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
    glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
    gl_has_errors();

    // Drawing of num_indices/3 triangles specified in the index buffer
    glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

void RenderSystem::drawToScreen()
{
    // Setting shaders
    glUseProgram(effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE]);
    gl_has_errors();

    // Clearing backbuffer
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, w, h);
    glDepthRange(0, 10);
    glClearColor(1.f, 0, 0, 1.0);
    glClearDepth(1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl_has_errors();
    
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);

    // Draw the screen texture on the quad geometry
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
    gl_has_errors();

    // add the "vignette" effect
    const GLuint vignette_program = effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE];

    // set clock
    GLuint time_uloc = glGetUniformLocation(vignette_program, "time");
    GLuint dead_timer_uloc = glGetUniformLocation(vignette_program, "darken_screen_factor");
    GLuint vignette_uloc = glGetUniformLocation(vignette_program, "vignette_factor");

    glUniform1f(time_uloc, (float)(glfwGetTime() * 10.0f));
    
    ScreenState& screen = registry.screenStates.get(screen_state_entity);
    glUniform1f(dead_timer_uloc, screen.darken_screen_factor);
    glUniform1f(vignette_uloc, screen.vignette_factor);
    gl_has_errors();

    // Set the vertex position
    GLint in_position_loc = glGetAttribLocation(vignette_program, "in_position");
    glEnableVertexAttribArray(in_position_loc);
    glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
    gl_has_errors();

    // Bind our texture in Texture Unit 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
    gl_has_errors();

    // Draw
    glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Render our game world
//void RenderSystem::draw()
void RenderSystem::draw(GAME_SCREEN_ID current_screen)
{
    // Getting size of window
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    // First render to the custom framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gl_has_errors();
    
    // clear backbuffer
    glViewport(0, 0, w, h);
    glDepthRange(0.00001, 10);
    
    // Dark background
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

    glClearDepth(10.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    gl_has_errors();

    mat3 projection_2D = createProjectionMatrix(camera_top_left);
    const bool ui_only_screen =
        current_screen != GAME_SCREEN_ID::PLAYING_SCREEN &&
        current_screen != GAME_SCREEN_ID::BASE_SCREEN;

    // ui rendering non playing screen
    if (ui_only_screen) {
        mat3 ui_projection = createProjectionMatrix({0.f, 0.f});

        //sort by z_index ascending
        std::vector<Entity> ui_entities;
        for (Entity entity : registry.renderRequests.entities) {
            if (!registry.uiComponents.has(entity)) continue;
            //if (registry.uiComponents.get(entity).screen_id != current_screen) continue;
            UIComponent& ui = registry.uiComponents.get(entity);
            if (ui.screen_id != current_screen) continue;
            if (!ui.visible) continue;
            ui_entities.push_back(entity);
        }
        std::sort(ui_entities.begin(), ui_entities.end(),
            [](Entity a, Entity b) {
                return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
            });

        for (Entity entity : ui_entities) {
            if (registry.motions.has(entity)) {
                drawTexturedMesh(entity, ui_projection);
            }
        }

        drawToScreen();

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        std::vector<Entity> text_entities;
        for (Entity e : registry.uiComponents.entities) {
            //if (registry.uiComponents.get(e).screen_id != current_screen) continue;
            UIComponent& ui = registry.uiComponents.get(e);
            if (ui.screen_id != current_screen) continue;
            if (!ui.visible) continue;
            if (registry.uiTexts.has(e) || registry.uiTextButtons.has(e)) {
                text_entities.push_back(e);
            }
        }
        //sort by z_index ascending
        std::sort(text_entities.begin(), text_entities.end(), 
            [](Entity a, Entity b) {
                return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
            });

        for (Entity e : text_entities) {
            if (!registry.motions.has(e)) continue;
            Motion& m = registry.motions.get(e);

            if (registry.uiTexts.has(e)) {
                UIText& lbl = registry.uiTexts.get(e);
                renderText(lbl.text, m.position.x, m.position.y, lbl.scale, lbl.color);
            }

            if (registry.uiTextButtons.has(e)) {
                UITextButton& opt = registry.uiTextButtons.get(e);
                float text_w = opt.label.size() * 15.f * opt.scale;
                float text_x = m.position.x - text_w / 2.f;
                float text_y = m.position.y - 10.f;
                renderText(opt.label, text_x, text_y, opt.scale, opt.color);
            }
        }

        glBindVertexArray(main_vao);
        glfwSwapBuffers(window);
        gl_has_errors();
        return;
    }

    // Draw background at bottom
    const std::vector<Entity> background_entities = registry.backgroundTags.entities;
    for (Entity entity : background_entities) {
        if (!registry.renderRequests.has(entity) || !registry.motions.has(entity)) {
            continue;
        }
        drawTexturedMesh(entity, projection_2D);
    }

    //playing screen the actual game 
    // Draw all entities with a render request to the frame buffer
    // Making sure that the UI is first element get rendered
    const std::vector<Entity> world_render_entities = registry.renderRequests.entities;
    for (Entity entity : world_render_entities)
    {
        if (registry.backgroundTags.has(entity)) {
            continue;
        }
        if (registry.uiTags.has(entity))
            continue;

        if (registry.uiComponents.has(entity))
            continue;

        if (registry.tutorialTriggers.has(entity))
            continue;

        if (registry.motions.has(entity)) {
            drawTexturedMesh(entity, projection_2D);
        }
    }

    const std::vector<Entity> ui_tag_render_entities = registry.renderRequests.entities;
    for (Entity entity : ui_tag_render_entities)
    {
        if (registry.backgroundTags.has(entity)) {
            continue;
        }
        if (!registry.uiTags.has(entity))
            continue;
        
        if (registry.tutorialTriggers.has(entity))
            continue;

        if (registry.motions.has(entity)) {
            drawTexturedMesh(entity, projection_2D);
        }
    }

    // Draw framebuffer to screen
    drawToScreen();

    

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    mat3 ui_projection = createProjectionMatrix({0.f, 0.f});
    std::vector<Entity> ui_entities;
    const std::vector<Entity> ui_render_entities = registry.renderRequests.entities;
    for (Entity entity : ui_render_entities) {
        if (!registry.uiComponents.has(entity)) continue;
        UIComponent& ui = registry.uiComponents.get(entity);
        if (ui.screen_id != current_screen) continue;
        if (!ui.visible) continue;
        ui_entities.push_back(entity);
    }
    std::sort(ui_entities.begin(), ui_entities.end(),
        [](Entity a, Entity b) {
            return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
        });

    for (Entity entity : ui_entities) {
        if (!registry.uiComponents.has(entity) || !registry.renderRequests.has(entity)) {
            continue;
        }
        if (registry.motions.has(entity)) {
            drawTexturedMesh(entity, ui_projection);
        }
    }

    combat_hud_system.draw(*this, current_screen);

    std::vector<Entity> text_entities;
    const std::vector<Entity> ui_component_entities = registry.uiComponents.entities;
    for (Entity e : ui_component_entities) {
        if (!registry.uiComponents.has(e)) continue;
        UIComponent& ui = registry.uiComponents.get(e);
        if (ui.screen_id != current_screen) continue;
        if (!ui.visible) continue;
        if (registry.uiTexts.has(e) || registry.uiTextButtons.has(e)) {
            text_entities.push_back(e);
        }
    }
    std::sort(text_entities.begin(), text_entities.end(),
        [](Entity a, Entity b) {
            return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
        });

    for (Entity e : text_entities) {
        if (!registry.motions.has(e)) continue;
        Motion& m = registry.motions.get(e);

        if (registry.uiTexts.has(e)) {
            UIText& lbl = registry.uiTexts.get(e);
            renderText(lbl.text, m.position.x, m.position.y, lbl.scale, lbl.color);
        }

        if (registry.uiTextButtons.has(e)) {
            UITextButton& opt = registry.uiTextButtons.get(e);
            float text_w = opt.label.size() * 15.f * opt.scale;
            float text_x = m.position.x - text_w / 2.f;
            float text_y = m.position.y - 10.f;
            renderText(opt.label, text_x, text_y, opt.scale, opt.color);
        }
    }

    for (Entity entity : registry.evacuationExit.entities) {
        if (registry.interactable.has(entity)) {
            Interactable& interactable = registry.interactable.get(entity);
            if (interactable.in_range && registry.motions.has(entity)) {
                Motion& motion = registry.motions.get(entity);
                EvacuationExit& exit = registry.evacuationExit.get(entity);
                
                float screen_x = motion.position.x - camera_top_left.x;
                float screen_y = motion.position.y - camera_top_left.y - 60.0f;
                

                vec3 text_color;
                std::string prompt_text;
                if (exit.is_active) {
                    int remaining_seconds = (int)std::ceil(exit.timer);
                    if (remaining_seconds < 1) remaining_seconds = 1;
                    
                    text_color = vec3(1.0f, 0.3f, 0.3f);
                    prompt_text = "Evacuating..." + std::to_string(remaining_seconds);
                } else if (exit.is_complete) {
                    text_color = vec3(0.3f, 1.0f, 0.3f);
                    prompt_text = "Completed!";
                } else {
                    text_color = vec3(1.0f, 1.0f, 0.0f);
                    prompt_text = "Press F to Exit";
                }
            
                renderText(prompt_text, screen_x - 70.0f, screen_y, 0.4f, text_color);
            }
        }
    }

    for (Entity entity : registry.interactable.entities) {
        if (registry.evacuationExit.has(entity) || registry.tutorialTriggers.has(entity) ||
        !registry.motions.has(entity) || !registry.renderRequests.has(entity)) {
            continue;
        }

        const Interactable& interactable = registry.interactable.get(entity);
        const RenderRequest& rr = registry.renderRequests.get(entity);
        if (!interactable.in_range) {
            continue;
        }

        std::string prompt_text = interactable.prompt_text;
        if (prompt_text.empty()) {
            if (rr.used_texture == TEXTURE_ASSET_ID::TOWER04) {
                prompt_text = "Press F to Deploy";
            } else if (rr.used_texture == TEXTURE_ASSET_ID::GREY_DEAD) {
                prompt_text = "Press F to Open Loadout";
            } else {
                continue;
            }
        }
        float prompt_offset_x = std::max(90.f, 4.2f * (float)prompt_text.size());

        const Motion& motion = registry.motions.get(entity);
        float screen_x = motion.position.x - camera_top_left.x;
        float screen_y = motion.position.y - camera_top_left.y - 60.0f;
        //renderText("Press E to Deploy", screen_x - 90.0f, screen_y, 0.4f, vec3(1.0f, 1.0f, 0.0f));
        renderText(prompt_text, screen_x - prompt_offset_x, screen_y, 0.4f, vec3(1.0f, 1.0f, 0.0f));
    }

    Entity nearest_trigger = Entity();
    bool found_trigger = false;
    float best_dist2 = std::numeric_limits<float>::max();

    vec2 player_pos = {0.f, 0.f};
    bool has_player_pos = false;
    if (!registry.players.entities.empty()) 
    {
        Entity player = registry.players.entities[0];
        if (registry.motions.has(player)) 
        {
            player_pos = registry.motions.get(player).position;
            has_player_pos = true;
        }
    }

    for (Entity entity : registry.tutorialTriggers.entities) 
    {
        if (!registry.interactable.has(entity) || !registry.motions.has(entity))
            continue;

        Interactable& interactable = registry.interactable.get(entity);
        if (!interactable.in_range)
            continue;

        if (!has_player_pos) 
        {
            nearest_trigger = entity;
            found_trigger = true;
            break;
        }

        Motion& motion = registry.motions.get(entity);
        vec2 d = motion.position - player_pos;
        float dist2 = d.x * d.x + d.y * d.y;

        if (!found_trigger || dist2 < best_dist2) {
            nearest_trigger = entity;
            best_dist2 = dist2;
            found_trigger = true;
        }
    }

    if (found_trigger) 
    {
        glBindVertexArray(main_vao);

        Motion& motion = registry.motions.get(nearest_trigger);
        TutorialTrigger& trigger = registry.tutorialTriggers.get(nearest_trigger);

        vec2 old_pos = motion.position;
        vec2 old_scale = motion.scale;

        motion.position.y -= trigger.prompt_y_offset;
        motion.scale = trigger.prompt_size;

        drawTexturedMesh(nearest_trigger, projection_2D);

        motion.position = old_pos;
        motion.scale = old_scale;
    }

    glBindVertexArray(main_vao);

    //backpack overlay
    {
        mat3 ui_projection = createProjectionMatrix({0.f, 0.f});

        std::vector<Entity> bp_entities;
        for (Entity entity : registry.renderRequests.entities) {
            if (!registry.uiComponents.has(entity)) continue;
            UIComponent& ui = registry.uiComponents.get(entity);
            if (ui.screen_id != GAME_SCREEN_ID::PLAYING_SCREEN) continue;
            if (!ui.visible) continue;
            if (ui.z_index < 10) continue;
            bp_entities.push_back(entity);
        }

        if (!bp_entities.empty()) {
            std::sort(bp_entities.begin(), bp_entities.end(), [](Entity a, Entity b) {
                    return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
                });

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_DEPTH_TEST);
            for (Entity entity : bp_entities) {
                if (registry.motions.has(entity)) {
                    drawTexturedMesh(entity, ui_projection);
                }
            }

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            std::vector<Entity> bp_text;
            for (Entity e : registry.uiComponents.entities) {
                UIComponent& ui = registry.uiComponents.get(e);
                if (ui.screen_id != GAME_SCREEN_ID::PLAYING_SCREEN) continue;
                if (!ui.visible) continue;
                if (ui.z_index < 10) continue;
                if (registry.uiTexts.has(e) || registry.uiTextButtons.has(e)) 
                    bp_text.push_back(e);
            }
            std::sort(bp_text.begin(), bp_text.end(), [](Entity a, Entity b) {
                    return registry.uiComponents.get(a).z_index < registry.uiComponents.get(b).z_index;
                });

            for (Entity e : bp_text) {
                if (!registry.motions.has(e)) continue;
                Motion& m = registry.motions.get(e);
                
                if (registry.uiTexts.has(e)) {
                    UIText& t = registry.uiTexts.get(e);
                    if (!t.text.empty()) {
                        renderText(t.text, m.position.x, m.position.y, t.scale, t.color);
                    }
                }
                
                if (registry.uiTextButtons.has(e)) {
                    UITextButton& opt = registry.uiTextButtons.get(e);
                    float text_w = opt.label.size() * 15.f * opt.scale;
                    float text_x = m.position.x - text_w / 2.f;
                    float text_y = m.position.y - 10.f;
                    renderText(opt.label, text_x, text_y, opt.scale, opt.color);
                }
            }
        }
    }
    
    float right_hud_y = 30.f;
    const float right_hud_line_height = 32.f;
    const float right_hud_scale = 0.40f;
    const float right_hud_info_scale = 0.34f;
    const float right_hud_left_anchor = (float)WINDOW_WIDTH_PX - 246.f;
    const float right_hud_screen_padding = 18.f;

    auto render_right_hud_text = [&](const std::string& text, const vec3& color, float scale) {
        float text_w = text.size() * 15.f * scale;
        float max_x = (float)WINDOW_WIDTH_PX - text_w - right_hud_screen_padding;
        float x = std::min(right_hud_left_anchor, max_x);
        renderText(text, x, right_hud_y, scale, color);
        right_hud_y += right_hud_line_height;
    };

    // FPS
    if (show_fps_counter) 
    {
        char fps_buffer[32];
        std::snprintf(fps_buffer, sizeof(fps_buffer), "FPS: %.1f", displayed_fps);
        render_right_hud_text(fps_buffer, vec3(1.0f, 1.0f, 0.35f), right_hud_scale);
    }

    // Current weapon + backpack ammo
    if (HUDSystem::is_enabled() &&
        current_screen == GAME_SCREEN_ID::PLAYING_SCREEN &&
        !registry.players.entities.empty()) {
        Entity player = registry.players.entities[0];

        if (registry.weaponStates.has(player) && registry.characterIdentities.has(player)) 
        {
            const CharacterType ctype = registry.characterIdentities.get(player).type;

            if (ctype == CharacterType::Fence)
            {
                const WeaponState& ws = registry.weaponStates.get(player);
                
                std::string weapon_name = "Pistol";
                switch (ws.current) {
                    case PrecisionWeaponType::Pistol:
                        weapon_name = "Pistol";
                        break;
                    case PrecisionWeaponType::Shotgun:
                        weapon_name = "Shotgun";
                        break;
                    case PrecisionWeaponType::Magnum:
                        weapon_name = "Magnum";
                        break;
            }

            std::string weapon_text = "Current Weapon: " + weapon_name;
            render_right_hud_text(weapon_text, vec3(0.9f, 0.9f, 1.0f), right_hud_info_scale);            
        }

            
        }

        int backpack_ammo = 0;
        if (registry.inventory.has(player)) {
            const auto& items = registry.inventory.get(player).items;
            for (const auto& item : items) {
                if (item.id == ItemId::Ammo) {
                    backpack_ammo = item.quantity;
                    break;
                }
            }
        }
        render_right_hud_text("Backpack Ammo: " + std::to_string(backpack_ammo),
                              vec3(0.82f, 0.90f, 1.0f),
                              right_hud_info_scale);
    }
    
    glBindVertexArray(main_vao);
    glfwSwapBuffers(window);
    gl_has_errors();
}

mat3 RenderSystem::createProjectionMatrix(vec2 top_left)
{
    float left   = top_left.x;
    float top    = top_left.y;
    float right  = top_left.x + (float)WINDOW_WIDTH_PX;
    float bottom = top_left.y + (float)WINDOW_HEIGHT_PX;

    float sx = 2.f / (right - left);
    float sy = 2.f / (top - bottom);
    float tx = -(right + left) / (right - left);
    float ty = -(top + bottom) / (top - bottom);

    return {
            {sx, 0.f, 0.f},
            {0.f, sy, 0.f},
            {tx, ty, 1.f}
    };
}
