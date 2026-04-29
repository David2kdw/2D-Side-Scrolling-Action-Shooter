#include "game/evacuation_system.hpp"
#include <iostream>

EvacuationSystem::EvacuationSystem() {
}

EvacuationSystem::~EvacuationSystem() {
}

Entity EvacuationSystem::createEvacuationExit(vec2 position) {
    Entity entity = Entity();

    Motion &motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.position.y -= 65.f;
    motion.scale = vec2(200.f, 200.f);

    Interactable &interactable = registry.interactable.emplace(entity);
    interactable.range = 100.f;

    registry.evacuationExit.emplace(entity);


    registry.renderRequests.insert(entity, {
        TEXTURE_ASSET_ID::GATE_SAFE,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
                                   });

    return entity;
}

bool EvacuationSystem::update(float dt) {
    evacuation_completed = false;

    for (Entity entity : registry.evacuationExit.entities) {
        EvacuationExit &exit = registry.evacuationExit.get(entity);
        if (exit.is_active) {
            exit.timer -= dt;
            
            Interactable &interactable = registry.interactable.get(entity);
            if (!interactable.in_range) {
                exit.is_active = false;
                exit.timer = 0.f;
                std::cout << "Evacuation cancelled Player left the area!" << std::endl;
                
            } else if (exit.timer <= 0.f) {
                exit.is_active = false;
                exit.is_complete = true;
                std::cout << "Evacuation successful!" << std::endl;
                evacuation_completed = true;
            } else {
                if (ceil(exit.timer) < ceil(exit.timer + dt)) {
                     std::cout << "Evacuating.. " << (int)ceil(exit.timer) << "s" << std::endl;
                }
            }
        }
    }

    return evacuation_completed;
}

void EvacuationSystem::clearAll() {
    while (registry.evacuationExit.entities.size() > 0) {
        registry.remove_all_components_of(registry.evacuationExit.entities.back());
    }
}