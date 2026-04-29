#pragma once

#include <string>
#include <vector>

#include "engine/common/common.hpp"
#include "engine/ecs/tiny_ecs.hpp"
#include "engine/render/render_types.hpp"
#include "engine/audio/audio_system.hpp"

struct Inventory;

enum class ItemId {
    None = 0,
    Gold = None + 1,
    Ammo = Gold + 1,
    Pill = Ammo + 1,
    RapidCyclingCore = Pill + 1,
    OverdriveCatalyst = RapidCyclingCore + 1,
    FortifiedMarrowNode = OverdriveCatalyst + 1,
    HomewardBone = FortifiedMarrowNode + 1,

    ReadableDocument_Fence_Weapon_1 = HomewardBone + 1,
    ReadableDocument_Fence_Weapon_2 = ReadableDocument_Fence_Weapon_1 + 1,
    ReadableDocument_Fence_Weapon_3 = ReadableDocument_Fence_Weapon_2 + 1,
    ReadableDocument_Fence_File = ReadableDocument_Fence_Weapon_3 + 1,
    ReadableDocument_Liangyi_File = ReadableDocument_Fence_File + 1,
    ReadableDocument_File_Background = ReadableDocument_Liangyi_File + 1,
    ReadableDocument_File_ACIA_Summary = ReadableDocument_File_Background + 1,
    ReadableDocument_File_Red_Moon_infection = ReadableDocument_File_ACIA_Summary + 1,
    ReadableDocument_File_Boss = ReadableDocument_File_Red_Moon_infection + 1,

    ReadableDocument_Map_File_1 = ReadableDocument_File_Boss + 1,
    ReadableDocument_Map_File_2 = ReadableDocument_Map_File_1 + 1,
    ReadableDocument_Map_File_3 = ReadableDocument_Map_File_2 + 1,
    ReadableDocument_Map_File_4 = ReadableDocument_Map_File_3 + 1,
    ReadableDocument_Map_File_5 = ReadableDocument_Map_File_4 + 1,
    ReadableDocument_Map_File_6 = ReadableDocument_Map_File_5 + 1,
    ReadableDocument_Map_File_7 = ReadableDocument_Map_File_6 + 1,
    ReadableDocument_Map_File_8 = ReadableDocument_Map_File_7 + 1,
    ReadableDocument_Map_File_9 = ReadableDocument_Map_File_8 + 1,
    ReadableDocument_Map_File_10 = ReadableDocument_Map_File_9 + 1,

    ITEM_COUNT = ReadableDocument_Map_File_10 + 1
};

enum class PassiveEffectType {
    None = 0,
    ReloadTimeMultiplier = None + 1,
    DamageMultiplier = ReloadTimeMultiplier + 1,
    MaxHealthFlat = DamageMultiplier + 1,
    EFFECT_COUNT = MaxHealthFlat + 1
};

struct Item {
    ItemId id = ItemId::None;
    int quantity = 0;
};

struct SkillItemSlot {
    ItemId item_id = ItemId::None;
    bool occupied = false;
};

struct SkillItemInventory {
    static constexpr int MAX_SKILL_ITEMS = 3;
    SkillItemSlot slots[MAX_SKILL_ITEMS];
};

struct PassiveEffect {
    PassiveEffectType type = PassiveEffectType::None;
    float value = 0.f;
};



inline bool operator==(const Item& a, const Item& b)
{
    return a.id == b.id && a.quantity == b.quantity;
}

inline bool operator<(const Item& a, const Item& b)
{
    if (a.id != b.id) {
        return static_cast<int>(a.id) < static_cast<int>(b.id);
    }
    return a.quantity < b.quantity;
}

// actual item registered
struct ItemDefinition {
    ItemId id = ItemId::None;
    const char* name = "Unknown";
    TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
    float radius = 8.f;
    vec2 scale = {24.f, 24.f};
    vec2 hitbox = {24.f, 24.f};

    bool stackable = true;
    bool usable = false;

    bool equippable_in_skill_list = false;

    PassiveEffect passive_effect{};
};

struct ItemComponent {
    Item item{};
    float radius = 12.f;
    vec2 hitbox = {24.f, 24.f};
    TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
};

enum class ItemUseResult {
    Success,
    RequestReturnToBase,
    MissingItem,
    NotUsable,
    MissingTargetState,
};

const ItemDefinition& get_item_definition(ItemId id);
Entity create_item_entity(vec2 position, const Item& item);

struct ItemPickupSystem {
    void set_audio(AudioSystem* audio) { audio_system = audio; }
    void step(float elapsed_ms, Entity player);

private:
    AudioSystem* audio_system = nullptr;
};

const std::vector<Item>* get_inventory_items(Entity player);
void print_inventory_items(Entity player);

bool is_valid_item_id(ItemId id);
int count_item(Inventory& inventory, ItemId id);
int consume_item(Inventory& inventory, ItemId id, int amount);
ItemUseResult try_use_item(Entity player, ItemId id);

void add_item(Inventory& inventory, ItemId id, int quantity);

void recompute_player_stats(Entity player);
bool equip_skill_item(Entity player, ItemId id);
bool unequip_skill_item(Entity player, int slot_index);

