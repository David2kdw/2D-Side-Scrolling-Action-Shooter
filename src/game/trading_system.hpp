//
// Created by zekai on 2026/2/28.
//
#include <string>
#include <unordered_map>
#include "engine/ecs/entity.hpp"
#include "game/item.hpp"
#include "game/components.hpp"

#ifndef RUN_GAME_TRADING_SYSTEM_HPP
#define RUN_GAME_TRADING_SYSTEM_HPP

class trading_system {

public:
    Entity find_nearby_merchant(Entity entity);
    TradeResult try_trade(const TradeRequests& request);
    TradeResult try_trade_hall(const TradeRequests& request);

private:
    TradeResult try_trade_impl(const TradeRequests& request, bool check_range);
    bool in_range(Entity a, Entity b, float range);
};





#endif //RUN_GAME_TRADING_SYSTEM_HPP