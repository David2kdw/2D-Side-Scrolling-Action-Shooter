//
// Created by zekai on 2026/2/28.
//

#include "trading_system.hpp"
#include <algorithm>
#include <iostream>

#include "registry.hpp"
#include "game/components.hpp"
#include "game/item.hpp"

static constexpr ItemId GOLD_ID = ItemId::Gold;

bool trading_system::in_range(Entity a, Entity b, float range) {
    if (!registry.motions.has(a) || !registry.motions.has(b)) {
        return false;
    }
    const Motion& motion_a = registry.motions.get(a);
    const Motion& motion_b = registry.motions.get(b);
    float dist = glm::distance(motion_a.position, motion_b.position);
    return dist <= range;
}

Entity trading_system::find_nearby_merchant(Entity player) {

    if (!registry.motions.has(player)) {
        return Entity();
    }
    Entity best = Entity();
    float best_dist = 10000000000.f;

    for (Entity e : registry.canTrade.entities) {
        CanTrade& trade = registry.canTrade.get(e);
        if (!trade.enable) continue;
        if (!registry.motions.has(e)) {
            continue;
        }

        float dist = glm::distance(registry.motions.get(player).position, registry.motions.get(e).position);
        if (dist <= trade.interact_range && dist < best_dist) {
            best_dist = dist;
            best = e;
        }
    }
    return best;
}

TradeResult trading_system::try_trade(const TradeRequests &request) {
    return try_trade_impl(request, true);
}

TradeResult trading_system::try_trade_hall(const TradeRequests &request) {
    return try_trade_impl(request, false);
}

TradeResult trading_system::try_trade_impl(const TradeRequests &request, bool check_range) {
    TradeResult result;

    if (!registry.inventory.has(request.player)) {
        result.reason = "player not inventory";
        return result;
    }

    if (!registry.canTrade.has(request.merchant)) {
        result.reason = "not merchant";
        return result;
    }

    Inventory& inventory = request.inventory_override
        ? *request.inventory_override
        :registry.inventory.get(request.player);
    CanTrade& trade = registry.canTrade.get(request.merchant);

    if (!trade.enable) {
        result.reason = "not enabled";
        return result;
    }

    if (check_range) {
        if (!in_range(request.player, request.merchant, trade.interact_range)) {
            result.reason = "too far";
            return result;
        }
    }

    if (request.quantity <= 0) {
        result.reason = "Invalid quantity";
        return result;
    }

    // Buy
    if (request.action == TradeAction::Buy) {

        if (trade.type == TradeType::SellOnly) {
            result.reason = "Sell only"; //该商店仅供出售
            return result;
        }

        auto iterator = trade.buy_price.find(request.item_id);
        if (iterator == trade.buy_price.end()) {
            result.reason = "Item not found";
            return result;
        }
        int unit_price = iterator->second;
        long long total_cost = 1LL * request.quantity * unit_price;
        if (total_cost > INT32_MAX) {
            result.reason = "Item too big";
            return result;
        }
        if (trade.use_stock) {
            int have = 0;
            auto stock = trade.stock.find(request.item_id);
            if (stock != trade.stock.end()) {
                have = stock->second;
            }
            if (have < request.quantity) {
                result.reason = "Out of stock";
                return result;
            }
        }
        int total_money = count_item(inventory, GOLD_ID);
        if (total_money < (int) total_cost) {
            result.reason = "No enough money";
            return result;
        }
        consume_item(inventory, GOLD_ID, (int)total_cost);
        add_item(inventory, request.item_id, request.quantity);

        if (trade.use_stock) {
            trade.stock[request.item_id] -= request.quantity;
        }
        result.success = true;
        return result;

    }


    // Sell
    if (request.action == TradeAction::Sell) {
        if (trade.type == TradeType::BuyOnly) {
            result.reason = "Buy only";
            return result;
        }

        auto iterator = trade.sell_price.find(request.item_id);
        if (iterator == trade.sell_price.end()) {
            result.reason = "Merchant don't want this item";
            return result;
        }

        int unit_price = iterator->second;
        long long total_gain = 1LL * request.quantity * unit_price;
        if (total_gain > INT32_MAX) {
            result.reason = "Item too big";
            return result;
        }

        int have_item = count_item(inventory, request.item_id);
        if (have_item < request.quantity) {
            result.reason = "No enough item";
            return result;
        }

        consume_item(inventory, request.item_id, request.quantity);
        add_item(inventory, GOLD_ID, (int ) total_gain);

        if (trade.use_stock) {
            trade.stock[request.item_id] += request.quantity;
        }
        result.success = true;
        return result;
    }

    result.reason = "Unknown action";
    return result;
}

















