#include "game/item.hpp"

#include <array>
#include <algorithm>
#include <iostream>
#include <vector>

#include "game/components.hpp"
#include "game/physics_system.hpp"
#include "game/registry.hpp"
#include "engine/common/common.hpp"

namespace {
    constexpr std::array<ItemDefinition, static_cast<size_t>(ItemId::ITEM_COUNT)> ITEM_DEFS = {
        {
            // None
            {
                ItemId::None,
                "  None",
                TEXTURE_ASSET_ID::TEXTURE_COUNT,
                0.f,
                {0.f, 0.f},
                {0.f, 0.f},
                false,
                false,
                false,
                {}
            },

            // Gold
            {
                ItemId::Gold,
                "  Gold",
                TEXTURE_ASSET_ID::ITEM_GOLD,
                12.f,
                {24.f, 24.f},
                {24.f, 24.f},
                true,
                false,
                false,
                {}
            },

            // Ammo
            {
                ItemId::Ammo,
                "  Ammo",
                TEXTURE_ASSET_ID::ITEM_AMMO,
                7.5f,
                {24.f, 24.f},
                {24.f, 24.f},
                true,
                false,
                false,
                {}
            },

            // Pill
            {
                ItemId::Pill,
                "  Pill",
                TEXTURE_ASSET_ID::ITEM_PILL,
                7.5f,
                {30.f, 30.f},
                {30.f, 30.f},
                true,
                true,
                false,
                {}
            },

            // Rapid Cycling Core
            {
                ItemId::RapidCyclingCore,
                "Rapid Cycling Core (Reduce Cooldown)",
                TEXTURE_ASSET_ID::ITEM_RAPID_CYCLING_CORE,
                8.f,
                {24.f, 24.f},
                {24.f, 24.f},
                false,
                false,
                true,
                { PassiveEffectType::ReloadTimeMultiplier, 0.8f }
            },

            // Overdrive Catalyst
            {
                ItemId::OverdriveCatalyst,
                "Overdrive Catalyst (Increase Damage)",
                TEXTURE_ASSET_ID::ITEM_OVERDRIVE_CATALYST,
                8.f,
                {24.f, 24.f},
                {24.f, 24.f},
                false,
                false,
                true,
                { PassiveEffectType::DamageMultiplier, 1.5f }
            },

            // Fortified Marrow Node
            {
                ItemId::FortifiedMarrowNode,
                "Fortified Marrow Node (HP Buff)",
                TEXTURE_ASSET_ID::ITEM_FORTIFIED_MARROW_NODE,
                8.f,
                {24.f, 24.f},
                {24.f, 24.f},
                false,
                false,
                true,
                { PassiveEffectType::MaxHealthFlat, 50.f }
            },

            // Homeward Bone
            {
                ItemId::HomewardBone,
                "  Homeward Bone",
                TEXTURE_ASSET_ID::ITEM_HOMEWARDBONE,
                8.f,
                {24.f, 24.f},
                {24.f, 24.f},
                true,
                true,
                false,
                {}
            },

            //////////////////// READABLE DOCUMENT BEGIN ///////////////////////
            {
                ItemId::ReadableDocument_Fence_Weapon_1,
                "Hexline: Pistol",
                TEXTURE_ASSET_ID::DOCUMENT_WEAPON_FENCE_1,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Fence_Weapon_2,
                "Spellburst: Shotgun",
                TEXTURE_ASSET_ID::DOCUMENT_WEAPON_FENCE_2,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Fence_Weapon_3,
                "Aetherpierce: Sniper Rifle",
                TEXTURE_ASSET_ID::DOCUMENT_WEAPON_FENCE_3,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Fence_File,
                "Fence File",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_FENCE,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Liangyi_File,
                "Liangyi File",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_LIANGYI,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_File_Background,
                "Background File",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_BACKGROUND,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_File_ACIA_Summary,
                "ACIA Summary File",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_ACIA_SUMMARY,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_File_Red_Moon_infection,
                "Red Infection File",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_RED_MOON,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_File_Boss,
                "File Boss",
                TEXTURE_ASSET_ID::DOCUMENT_FILE_BOSS,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_1,
                "Map File 1",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_1,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_2,
                "Map File 2",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_2,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_3,
                "Map File 3",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_3,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_4,
                "Map File 4",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_4,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_5,
                "Map File 5",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_5,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_6,
                "Map File 6",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_6,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_7,
                "Map File 7",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_7,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_8,
                "Map File 8",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_8,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_9,
                "Map File 9",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_9,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            },

            {
                ItemId::ReadableDocument_Map_File_10,
                "Map File 10",
                TEXTURE_ASSET_ID::DOCUMENT_MAP_NOTE_10,
                8.f,
                {24.f, 17.f},
                {24.f, 17.f},
                false,
                false,
                false,
                {}
            }


            //////////////////// READABLE DOCUMENT END ///////////////////////
        }
    };
}

const ItemDefinition& get_item_definition(ItemId id)
{
    for (const auto& def : ITEM_DEFS) {
        if (def.id == id) return def;
    }
    return ITEM_DEFS[0];
}

bool is_valid_item_id(ItemId id)
{
    switch (id) {
        case ItemId::None:
        case ItemId::Gold:
        case ItemId::Ammo:
        case ItemId::Pill:
        case ItemId::RapidCyclingCore:
        case ItemId::OverdriveCatalyst:
        case ItemId::FortifiedMarrowNode:
        case ItemId::HomewardBone:

        case ItemId::ReadableDocument_Fence_Weapon_1:
        case ItemId::ReadableDocument_Fence_Weapon_2:
        case ItemId::ReadableDocument_Fence_Weapon_3:
        case ItemId::ReadableDocument_Fence_File:
        case ItemId::ReadableDocument_Liangyi_File:
        case ItemId::ReadableDocument_File_Background:
        case ItemId::ReadableDocument_File_ACIA_Summary:
        case ItemId::ReadableDocument_File_Red_Moon_infection:
        case ItemId::ReadableDocument_File_Boss:

        case ItemId::ReadableDocument_Map_File_1:
        case ItemId::ReadableDocument_Map_File_2:
        case ItemId::ReadableDocument_Map_File_3:
        case ItemId::ReadableDocument_Map_File_4:
        case ItemId::ReadableDocument_Map_File_5:
        case ItemId::ReadableDocument_Map_File_6:
        case ItemId::ReadableDocument_Map_File_7:
        case ItemId::ReadableDocument_Map_File_8:
        case ItemId::ReadableDocument_Map_File_9:
        case ItemId::ReadableDocument_Map_File_10:

            return true;
    case ItemId::ITEM_COUNT:
    default:
        return false;
    }
}

Entity create_item_entity(vec2 position, const Item& item)
{
    Entity e = Entity();

    const ItemDefinition& def = get_item_definition(item.id);

    Motion& motion = registry.motions.emplace(e);
    Hitbox& hitbox = registry.hitbox.emplace(e);
    Physics& physics = registry.physics.emplace(e);
    ItemComponent& item_comp = registry.itemComponents.emplace(e);

    motion.position = position;
    motion.scale = def.scale;
    motion.velocity = vec2(0.f, 0.f);

    hitbox.size = def.hitbox;
    physics.gravity = GRAVITY;

    item_comp.item = item;
    item_comp.radius = def.radius;
    item_comp.hitbox = def.hitbox;
    item_comp.texture = def.texture;

    registry.renderRequests.insert(e, {
        def.texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    return e;
}

namespace {
void add_item_to_inventory(Inventory& inv, const Item& item)
{
    const ItemDefinition& def = get_item_definition(item.id);

    if (def.stackable) {
        for (auto& existing : inv.items) {
            if (existing.id == item.id) {
                existing.quantity += item.quantity;
                return;
            }
        }
    }

    inv.items.push_back(item);
}
}

void ItemPickupSystem::step(float elapsed_ms, Entity player)
{
    (void)elapsed_ms;
    if (!registry.motions.has(player) || !registry.hitbox.has(player)) return;

    if (!registry.inventory.has(player)) {
        registry.inventory.emplace(player);
    }

    const Motion& pm = registry.motions.get(player);
    const Hitbox& ph = registry.hitbox.get(player);

    std::vector<Entity> to_remove;
    for (Entity e : registry.itemComponents.entities) {
        if (!registry.itemComponents.has(e) || !registry.motions.has(e) || !registry.hitbox.has(e)) continue;

        const Motion& im = registry.motions.get(e);
        const Hitbox& ih = registry.hitbox.get(e);

        if (aabb_overlap(pm.position, ph.size, im.position, ih.size)) {
            Inventory& inv = registry.inventory.get(player);
            const ItemComponent& ic = registry.itemComponents.get(e);
            add_item_to_inventory(inv, ic.item);
            const ItemDefinition& def = get_item_definition(ic.item.id);

            if (audio_system) 
            {
                ItemId picked_id = ic.item.id;
                if (picked_id == ItemId::Ammo)
                {
                    audio_system->play_sound("pickup_ammo");
                }
                else if (picked_id == ItemId::Gold)
                {
                    audio_system->play_sound("pickup_coin");
                }
                else if (picked_id == ItemId::Pill)
                {
                    audio_system->play_sound("pickup_healing");
                }
                else if (picked_id >= ItemId::ReadableDocument_Fence_Weapon_1)
                {
                    audio_system->play_sound("pickup_doc");
                }
                else
                {
                    audio_system->play_sound("active");
                }
            }

            std::cout << "Picked up " << ic.item.quantity << " " << def.name << std::endl;
            to_remove.push_back(e);
        }
    }

    for (Entity e : to_remove) {
        registry.remove_all_components_of(e);
    }
}

const std::vector<Item>* get_inventory_items(Entity player)
{
    if (!registry.inventory.has(player)) return nullptr;
    return &registry.inventory.get(player).items;
}

void print_inventory_items(Entity player)
{
    if (!registry.inventory.has(player)) {
        std::cout << "Inventory empty." << std::endl;
        return;
    }

    const auto& items = registry.inventory.get(player).items;
    if (items.empty()) {
        std::cout << "Inventory empty." << std::endl;
        return;
    }

    std::cout << "Inventory:" << std::endl;
    for (const auto& item : items) {
        const ItemDefinition& def = get_item_definition(item.id);
        std::cout << "- " << def.name << " x" << item.quantity << std::endl;
    }
}

Item* find_item(Inventory& inventory, ItemId id) {
    for (auto& item : inventory.items) {
        if (item.id == id) return &item;
    }
    return nullptr;
}

int consume_item(Inventory& inventory, ItemId id, int amount) {
    if (amount <= 0) return 0;
    Item* item = find_item(inventory, id);
    if (!item) return 0;

    int take = std::min(item->quantity, amount); //protect method from over consuming
    item -> quantity -= take;

    if (item -> quantity <= 0) {
        inventory.items.erase(
            std::remove_if(inventory.items.begin(), inventory.items.end(), [&](const Item& x) {
                return x.id == id;}), inventory.items.end()
                );
    }

    return take;
}

int count_item(Inventory& inventory, ItemId id) {
    for (auto& item : inventory.items) {
        if (item.id == id) return item.quantity;
    }
    return 0;
}

ItemUseResult try_use_item(Entity player, ItemId id) {
    if (!registry.inventory.has(player)) {
        return ItemUseResult::MissingItem;
    }

    switch (id) {
        case ItemId::Pill: {
            if (!registry.health.has(player)) {
                return ItemUseResult::MissingTargetState;
            }

            Inventory& inventory = registry.inventory.get(player);
            if (consume_item(inventory, ItemId::Pill, 1) <= 0) {
                return ItemUseResult::MissingItem;
            }

            Health& hp = registry.health.get(player);
            constexpr float HEAL_AMOUNT = 15.f;
            hp.hp = std::min(hp.hp + HEAL_AMOUNT, hp.max_hp);
            return ItemUseResult::Success;
        }

        case ItemId::HomewardBone: {
            Inventory& inventory = registry.inventory.get(player);
            if (consume_item(inventory, ItemId::HomewardBone, 1) <= 0) {
                return ItemUseResult::MissingItem;
            }

            return ItemUseResult::RequestReturnToBase;
        }

        case ItemId::RapidCyclingCore:
        case ItemId::OverdriveCatalyst:
        case ItemId::FortifiedMarrowNode:
        case ItemId::Gold:
        case ItemId::Ammo:
        case ItemId::None:
        case ItemId::ITEM_COUNT:
        default:
            return ItemUseResult::NotUsable;
    }
}

void add_item(Inventory& inventory, ItemId id, int quantity) {
    if (!is_valid_item_id(id) || id == ItemId::ITEM_COUNT || id == ItemId::None || quantity <= 0) {
        return;
    }

    const ItemDefinition& def = get_item_definition(id);
    if (def.stackable) {
        for (auto& item : inventory.items) {
            if (item.id == id) {
                item.quantity += quantity;
                return;
            }
        }
    }

    inventory.items.push_back(Item{ id, quantity });
}

void recompute_player_stats(Entity player)
{
    if (!registry.combatStats.has(player)) {
        return;
    }

    CombatStats& stats = registry.combatStats.get(player);

    stats.final_damage = stats.base_damage;
    stats.final_max_health = stats.base_max_health;
    stats.final_reload_time_ms = stats.base_reload_time_ms;

    if (!registry.skillItemInventories.has(player)) {
        if (registry.damage.has(player)) {
            registry.damage.get(player).dmg = stats.final_damage;
        }

        if (registry.health.has(player)) {
            Health& hp = registry.health.get(player);
            hp.hp = std::min(hp.hp, stats.final_max_health);
        }

        return;
    }

    const SkillItemInventory& inv = registry.skillItemInventories.get(player);

    for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; i++) {
        const SkillItemSlot& slot = inv.slots[i];
        if (!slot.occupied) {
            continue;
        }

        const ItemDefinition& def = get_item_definition(slot.item_id);
        const PassiveEffect& effect = def.passive_effect;

        switch (effect.type) {
        case PassiveEffectType::ReloadTimeMultiplier:
            stats.final_reload_time_ms *= effect.value;
            break;

        case PassiveEffectType::DamageMultiplier:
            stats.final_damage *= effect.value;
            break;

        case PassiveEffectType::MaxHealthFlat:
            stats.final_max_health += effect.value;
            break;

        case PassiveEffectType::None:
        case PassiveEffectType::EFFECT_COUNT:
        default:
            break;
        }
    }

    if (registry.damage.has(player)) {
        registry.damage.get(player).dmg = stats.final_damage;
    }

    if (registry.health.has(player)) {
        Health& hp = registry.health.get(player);
        hp.max_hp = stats.final_max_health;
        hp.hp = std::min(hp.hp, hp.max_hp);
    }
}

bool equip_skill_item(Entity player, ItemId id) {

    const ItemDefinition& def = get_item_definition(id);
    if (!def.equippable_in_skill_list) {
        return false;
    }

    if (!registry.skillItemInventories.has(player)) {
        registry.skillItemInventories.emplace(player);
    }

    auto& inv = registry.skillItemInventories.get(player);


    for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; i++) {
        if (inv.slots[i].occupied && inv.slots[i].item_id == id) {
            return false;
        }
    }

    for (int i = 0; i < SkillItemInventory::MAX_SKILL_ITEMS; i++) {
        if (!inv.slots[i].occupied) {
            inv.slots[i].item_id = id;
            inv.slots[i].occupied = true;

            recompute_player_stats(player);

            return true;
        }
    }

    return false;
}

bool unequip_skill_item(Entity player, int slot_index)
{
    if (!registry.skillItemInventories.has(player)) {
        return false;
    }

    auto& inv = registry.skillItemInventories.get(player);

    if (slot_index < 0 || slot_index >= SkillItemInventory::MAX_SKILL_ITEMS) {
        return false;
    }

    if (!inv.slots[slot_index].occupied) {
        return false;
    }

    inv.slots[slot_index].occupied = false;
    inv.slots[slot_index].item_id = ItemId::None;

    recompute_player_stats(player);

    return true;
}


