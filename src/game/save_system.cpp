//
// Created by zekai on 2026/2/26.
//

#include "save_system.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

#include <fstream>
#include <filesystem>

#include "registry.hpp"

using json = nlohmann::json;

// SaveSystem::SaveSystem(std::string save_path) : path(std::move(save_path)) {

// }

//UI slot helper
std::string SaveSystem::slot_path(int slot_id) {
    return "saves/save" + std::to_string(slot_id) + ".json";
}

bool SaveSystem::slot_exists(int slot_id) {
    namespace fs = std::filesystem;
    fs::path p(slot_path(slot_id));
    if (!fs::exists(p)) return false;

    // Lightweight validation: try to parse and check version
    try {
        std::ifstream fin(p, std::ios::binary);
        if (!fin.is_open()) return false;
        json j;
        fin >> j;
        return j.contains("version");
    } catch (...) {
        return false;
    }
}

int SaveSystem::slot_gold(int slot_id) {
    namespace fs = std::filesystem;
    fs::path p(slot_path(slot_id));
    if (!fs::exists(p)) return 0;

    try {
        std::ifstream fin(p, std::ios::binary);
        if (!fin.is_open()) return 0;
        json j;
        fin >> j;
        if (!j.contains("inventory") || !j["inventory"].contains("items")) return 0;
        for (const auto& one : j["inventory"]["items"]) {
            if (!one.contains("id") || !one.contains("count")) continue;
            if ((ItemId)(int)one["id"] == ItemId::Gold) {
                return (int)one["count"];
            }
        }
    } catch (...) {}
    return 0;
}

//bool SaveSystem::write(const std::string& content) const {
bool SaveSystem::write(const std::string& content, const std::string& path) const {
    namespace fs = std::filesystem;
    fs::path p(path);
    fs::create_directories(p.parent_path());

    fs::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream fout(tmp, std::ios::binary | std::ios::trunc);
        if (!fout.is_open()) {
            std::cerr << "Could not open file " << tmp << std::endl;
            return false;
        }
        fout.write(content.data(), (std::streamsize)content.size());
        fout.flush();
        if (!fout.good()) {
            std::cerr << "Could not write to file " << tmp << std::endl;
            return false;
        }
    }

    std::error_code error_code;
    fs::rename(tmp, p, error_code);
    if (error_code) {
        fs::remove(p, error_code);
        error_code.clear();
        fs::rename(tmp, p, error_code);
        if (error_code) {
            std::cerr << "Could not rename file " << tmp << std::endl;
            return false;
        }

    }
    return true;
}


//bool SaveSystem::save(Entity player_entity) {
bool SaveSystem::save(Entity player_entity, int slot_id) {
    if (!registry.inventory.has(player_entity)) {
        return false;
    }
    Inventory& inventory = registry.inventory.get(player_entity);
    json j;
    j["version"] = 1;
    j["inventory"]["items"] = json::array();
    for (auto& item : inventory.items) {
        json one;
        one["id"] = (int)item.id;
        one["count"] = item.quantity;
        j["inventory"]["items"].push_back(one);
    }

    j["progression"]["stage1_cleared"] = stage1_clear;
    j["progression"]["stage2_cleared"] = stage2_clear;

    const std::string dumped = j.dump(2);
    return write(dumped, slot_path(slot_id));
}


bool SaveSystem::load(Entity player_entity, int slot_id) {
    namespace fs = std::filesystem;

    std::string path = slot_path(slot_id);
    fs::path p(path);
    if (!fs::exists(p)) {
        std::cerr << "Could not find file " << path << std::endl;
        return false;
    }
    std::ifstream fin(p, std::ios::binary);
    if (!fin.is_open()) {
        std::cerr << "Could not open file " << path << std::endl;
        return false;
    }

    json j;
    try {
        fin >> j;
    } catch (std::exception& e) {
        std::cerr << "Could not read from file " << path << std::endl;
        return false;
    }

    if (!registry.inventory.has(player_entity)) {
        registry.inventory.emplace(player_entity); // make sure player have inventory
    }
    Inventory& inventory = registry.inventory.get(player_entity);
    inventory.items.clear();

    if (!j.contains("inventory") || !j["inventory"].contains("items")) {
        std::cerr << "Could not read from file " << path << std::endl;
        return false;
    }

    for (const auto& one : j["inventory"]["items"]) {
        if (!one.contains("id") || !one.contains("count")) {
            continue;
        }
        Item item;
        item.id = (ItemId) (int)one["id"];
        item.quantity = (int)one["count"];

        if (is_valid_item_id(item.id) && item.quantity > 0) {
            inventory.items.push_back(item);
        }
    }

    stage1_clear = false;
    stage2_clear = false;

    if (j.contains("progression")) 
    {
        const auto& progress = j["progression"];
        if (progress.contains("stage1_cleared")) 
        {
            stage1_clear = (bool)progress["stage1_cleared"];
        }
        if (progress.contains("stage2_cleared")) 
        {
            stage2_clear = (bool)progress["stage2_cleared"];
        }
    }

    return true;
}


