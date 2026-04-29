//
// Created by zekai on 2026/2/7.
//

#ifndef RUN_GAME_HIPSHOT_SYSTEM_HPP
#define RUN_GAME_HIPSHOT_SYSTEM_HPP
#include "glm/vec2.hpp"



class hipshot_system
{
public:

    void set_camera(glm::vec2 cam) {
        camera_pos = cam;
    }

    void set_player(glm::vec2 pos) {
        player_pos = pos;
    }

    void shoot();


private:
    float BULLET_SPEED = 1000.f;
    float BULLET_LIFETIME = 5000.f;
    float BULLET_RADIUS = 8.f;
    glm::vec2 player_pos = {0.f, 0.f};
    glm::vec2 camera_pos = {0.f, 0.f};

};

#endif //RUN_GAME_HIPSHOT_SYSTEM_HPP