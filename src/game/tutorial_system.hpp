#pragma once

#include "engine/common/common.hpp"

enum class RunMode { Normal = 0, Tutorial };

class TutorialSystem {
    
public:
    TutorialSystem() = default;

    void start_tutorial();

    void end_tutorial();

    bool is_tutorial() const { return mode_ == RunMode::Tutorial; }

    RunMode mode() const { return mode_; }

    bool should_disable_save() const { return is_tutorial(); }

    const char* tutorial_map_path() const { return "data/levels/tutorial_map_new.txt"; }

    void apply_player_boost(Entity player) const;

private:
    RunMode mode_ = RunMode::Normal;
};
