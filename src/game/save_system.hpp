//
// Created by zekai on 2026/2/26.
//

// #ifndef RUN_GAME_SAVE_SYSTEM_HPP
// #define RUN_GAME_SAVE_SYSTEM_HPP

#pragma once

#include "engine/ecs/entity.hpp"
#include "engine/ecs/tiny_ecs.hpp"
#include "game/components.hpp"
#include "game/item.hpp"

#include <string>

class SaveSystem {
    public:
        //explicit SaveSystem(std::string filePath = "saves/profile_save.json");

        SaveSystem() = default;

        //ui slot helper
        static std::string slot_path(int slot_id);
        static bool slot_exists(int slot_id);
        static int  slot_gold(int slot_id);

        //bool save(Entity player_entity);
        bool save(Entity player_entity, int slot_id);
   
        //bool load(Entity player_entity);
        bool load(Entity player_entity, int slot_id);

        bool stage1_clear = false;
        bool stage2_clear = false;

    private:
        std::string path;

        //bool write(const std::string& content) const;
        bool write(const std::string& content, const std::string& path) const;
};

//#endif //RUN_GAME_SAVE_SYSTEM_HPP