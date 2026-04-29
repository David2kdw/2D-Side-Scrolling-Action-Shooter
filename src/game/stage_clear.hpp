#pragma once

#include <string>

#include "game/components.hpp"
#include "game/item.hpp"

class UISystem;
class AudioSystem;
class WorldSystem;

struct StageClearSystem {

    void init(UISystem* ui, AudioSystem* audio);

    void begin(WorldSystem& world);
    void close();

    const StageClear& data() const { return stageClearData; }

private:

    StageClear stageClearData{};
    bool openOrNot = false;

    UISystem* ui_system = nullptr;
    AudioSystem* audio_system = nullptr;
};