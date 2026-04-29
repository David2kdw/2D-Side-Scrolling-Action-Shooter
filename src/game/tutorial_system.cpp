#include "tutorial_system.hpp"
#include "game/registry.hpp"
#include "game/item.hpp"
#include <iostream>

void TutorialSystem::start_tutorial() {
    mode_ = RunMode::Tutorial;
    std::cout << "Tutorial started" << std::endl;
}

void TutorialSystem::end_tutorial() {
    mode_ = RunMode::Normal;
    std::cout << "Tutorial ended" << std::endl;
}

void TutorialSystem::apply_player_boost(Entity player) const {
    if (registry.health.has(player)) {
        registry.health.get(player).hp = 100000.f;
    }

    if (registry.inventory.has(player)) {
        Inventory& inv = registry.inventory.get(player);
        // bool found = false;
        // for (auto& item : inv.items) {
        //     if (item.id == ItemId::Ammo) {
        //         item.quantity = 100000;
        //         found = true;
        //         break;
        //     }
        // }
        // if (!found) {
        //     inv.items.push_back(Item{ItemId::Ammo, 100000});
        // }
        add_item(inv, ItemId::Ammo, 10000);
        add_item(inv, ItemId::Pill, 10);
    }

    std::cout << "player boosted hp=100000, ammo=100000, pills=10" << std::endl;
}
