#include "game/destructible.hpp"

#include "game/item.hpp"
#include "game/registry.hpp"
#include <algorithm>
#include <random>

namespace {
constexpr DestructibleConfig WOODBOX_CFG = {
    DestructibleType::WoodBox,
    20.f,
    {45.f, 45.f},
    {45.f, 45.f},
    TEXTURE_ASSET_ID::ITEM_WOODBOX
};

const DestructibleConfig& get_config_impl(DestructibleType type)
{
    (void)type;
    return WOODBOX_CFG;
}

void add_default_drops(Dropable& dropable)
{
    dropable.item_to_weight.emplace(Item{ItemId::Gold, 20}, 1.f);
    dropable.item_to_weight.emplace(Item{ItemId::Pill, 1}, 1.f);
    dropable.item_to_weight.emplace(Item{ItemId::Ammo, 20}, 1.f);

    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_1, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_2, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_3, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_4, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_5, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_6, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_7, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_8, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_9, 1}, 0.1f);
    dropable.item_to_weight.emplace(Item{ItemId::ReadableDocument_Map_File_10, 1}, 0.1f);
}

bool pick_weighted_item(const Dropable& dropable, Item& out_item)
{
    if (dropable.item_to_weight.empty()) return false;

    float total = 0.f;
    for (const auto& kv : dropable.item_to_weight) {
        total += std::max(0.f, kv.second);
    }
    if (total <= 0.f) return false;

    static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(0.f, total);
    float pick = dist(rng);

    float acc = 0.f;
    for (const auto& kv : dropable.item_to_weight) {
        acc += std::max(0.f, kv.second);
        if (pick <= acc) {
            out_item = kv.first;
            return true;
        }
    }

    out_item = dropable.item_to_weight.begin()->first;
    return true;
}
}

const DestructibleConfig& get_destructible_config(DestructibleType type)
{
    return get_config_impl(type);
}

Entity create_destructible(vec2 position, DestructibleType type)
{
    Entity e = Entity();
    const DestructibleConfig& cfg = get_destructible_config(type);

    registry.destructibles.emplace(e).type = type;
    Motion& motion = registry.motions.emplace(e);
    Hitbox& hitbox = registry.hitbox.emplace(e);
    Health& health = registry.health.emplace(e);
    Physics& physics = registry.physics.emplace(e);
    Dropable& dropable = registry.dropable.emplace(e);

    motion.position = position;
    motion.scale = cfg.scale;
    hitbox.size = cfg.hitbox;
    health.hp = cfg.max_hp;
    physics.gravity = GRAVITY;

    add_default_drops(dropable);

    registry.renderRequests.insert(e, {
        cfg.texture,
        EFFECT_ASSET_ID::TEXTURED,
        GEOMETRY_BUFFER_ID::SPRITE
    });

    return e;
}

bool destructible_apply_damage(Entity d, float damage, AudioSystem* audio_system)
{
    if (!registry.destructibles.has(d) || !registry.health.has(d)) return false;

    Health& hp = registry.health.get(d);
    hp.hp -= damage;
    if (hp.hp > 0.f) return true;

    if (audio_system) {
        audio_system->play_sound("break_container");
    }

    if (registry.dropable.has(d) && registry.motions.has(d)) {
        const Dropable& dropable = registry.dropable.get(d);
        Item drop_item{};
        if (pick_weighted_item(dropable, drop_item)) {
            create_item_entity(registry.motions.get(d).position, drop_item);
        }
    }

    registry.remove_all_components_of(d);
    return true;
}
