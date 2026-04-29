#pragma once

#include "engine/common/common.hpp"
#include "game/registry.hpp"

class RenderSystem;

class EvacuationSystem
{
public:
    EvacuationSystem();
    
    ~EvacuationSystem();

    Entity createEvacuationExit(vec2 position);
        
    bool update(float dt);
    
    void clearAll();

private:
    bool evacuation_completed = false;
};