#pragma once
#ifndef KITCHEN_ORDER_ORDER_MANAGER_H
#define KITCHEN_ORDER_ORDER_MANAGER_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "common/KitchenContracts.h"
#include "order/LevelConfig.h"
#include "order/Order.h"

namespace kitchen {

    // 一次交付判定的结果。
    struct SubmitOutcome {
        bool accepted = false;
        int orderId = -1;
        int score = 0;
        int combo = 0;        // 本次结算后的连击数
        std::string recipeId;
        Failure failure = Failure::None;
        std::string message;  // 中文提示，直接显示
    };

    // 订单池 + 交付匹配 + 计分。纯 C++，不依赖引擎。
    class OrderManager {
    public:
        void configure(const LevelDef& level);
        void reset();

        // 每帧调用，传入“当前游戏时间（秒）”。
        void advance(double elapsedSeconds);

        // 交付判定。只认 DishStatus::Complete。
        SubmitOutcome submit(const DishResult& dish);

        const std::vector<Order>& orders() const { return _orders; }
        std::vector<const Order*> activeOrders() const;
        int activeCount() const;

        int score() const { return _score; }
        int combo() const { return _combo; }   // 当前连击数（超时清零）
        int completedCount() const { return _completed; }
        int failedCount() const { return _failed; }
        const LevelDef& level() const { return _level; }

        double levelRemaining(double elapsedSeconds) const;
        bool levelFinished(double elapsedSeconds) const;
        bool passed() const;

        // 事件：HUD 订阅，用来弹提示、刷新卡片。
        std::function<void(const Order&)> onOrderSpawned;
        std::function<void(const Order&)> onOrderCompleted;
        std::function<void(const Order&)> onOrderFailed;

    private:
        void spawn();
        int scoreFor(const Order& order) const;
        std::uint32_t nextRandom();

        LevelDef _level;
        std::vector<Order> _orders;
        std::uint32_t _rngState = 2026u;
        double _lastElapsed = 0.0;
        double _nextSpawnAt = 0.0;
        bool _started = false;
        int _nextOrderId = 1;
        int _score = 0;
        int _completed = 0;
        int _failed = 0;
        int _combo = 0;        // 连续成功出餐次数（超时清零）
    };

}  // namespace kitchen

#endif
