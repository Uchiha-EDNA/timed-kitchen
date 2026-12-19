#include "order/OrderManager.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <chrono>

namespace kitchen {
    namespace {

        int roundToInt(double value) {
            return value < 0.0 ? 0 : static_cast<int>(value + 0.5);
        }

    }  // namespace

    void OrderManager::configure(const LevelDef& level) {
        _level = level;
        reset();
    }

    void OrderManager::reset() {
        _orders.clear();
        _nextOrderId = 1;
        _score = 0;
        _completed = 0;
        _failed = 0;
        _combo = 0;
        _started = false;
        _lastElapsed = 0.0;
        _nextSpawnAt = 0.0;  // 开局第一帧就出单
        // 用当前时间作种子：每次开局/重开的出单顺序都不同
        const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
        _rngState = static_cast<std::uint32_t>(ticks) ^
                    static_cast<std::uint32_t>(_level.index + 1) * 2654435761u;
        if (_rngState == 0) {
            _rngState = 2026u;
        }
    }

    std::uint32_t OrderManager::nextRandom() {
        std::uint32_t x = _rngState;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        _rngState = x;
        return x;
    }

    int OrderManager::activeCount() const {
        int count = 0;
        for (const auto& order : _orders) {
            if (order.isActive()) {
                ++count;
            }
        }
        return count;
    }//active订单会有数量限制

    std::vector<const Order*> OrderManager::activeOrders() const {
        std::vector<const Order*> result;
        result.reserve(_orders.size());
        for (const auto& order : _orders) {
            if (order.isActive()) {
                result.push_back(&order);
            }
        }
        return result;
    }//返回指向active的order的指针的数组，指针可以修改，但是指向的order不可以修改（只读）

    void OrderManager::spawn() {
        if (_level.pool.empty()) {
            return;
        }
        const std::size_t index = static_cast<std::size_t>(nextRandom() % _level.pool.size());
        const OrderRecipeDef& recipe = _level.pool[index];

        _orders.emplace_back(_nextOrderId++, recipe, _level.orderTimeLimit);
        if (onOrderSpawned) {
            onOrderSpawned(_orders.back());
        }
    }//向池子里加入一道菜

    void OrderManager::advance(double elapsedSeconds)//传入当前游戏时间
    {
        if (!_started) {
            _started = true;
            _lastElapsed = elapsedSeconds;
        }

        const double now = elapsedSeconds > _lastElapsed ? elapsedSeconds : _lastElapsed;
        const double dt = now - _lastElapsed;
        _lastElapsed = now;

        // 1) 扣时间、判超时
        for (auto& order : _orders) {
            if (!order.isActive()) {
                continue;
            }
            order.tick(dt);
            if (order.remaining() <= 0.0) {
                order.fail("超时");
                ++_failed;
                _combo = 0;                 // 超时打断连击
                if (onOrderFailed) {
                    onOrderFailed(order);
                }
            }
        }

        // 2) 池子空了：立即补一单（不用等间隔），连击不清零
        if (activeCount() == 0) {
            spawn();
            _nextSpawnAt = now + _level.spawnInterval;
            return;
        }

        // 3) 按间隔补单（数量有上限）
        if (now >= _nextSpawnAt) {
            if (activeCount() < _level.maxActiveOrders) {
                spawn();
            }
            _nextSpawnAt = now + _level.spawnInterval;
        }
    }

    int OrderManager::scoreFor(const Order& order) const {
        int base = 10;
        if (const OrderRecipeDef* recipe = findOrderRecipe(_level, order.recipe().id)) {
            base = recipe->baseScore;
        }//基础得分
        const int bonus = roundToInt(5.0 * order.ratio());//剩余时间附加分
        return base + bonus;
    }//计算完成某一道菜的分数

    SubmitOutcome OrderManager::submit(const DishResult& dish) {
        SubmitOutcome outcome;
        outcome.recipeId = dish.recipeId;

        if (dish.status == DishStatus::EmptyPlate) {
            outcome.failure = Failure::InvalidDish;
            outcome.message = "空盘子不能出餐";
            return outcome;
        }
        if (dish.status == DishStatus::Incomplete) {
            outcome.failure = Failure::InvalidDish;
            outcome.message = "这道菜还没做完";
            return outcome;
        }
        if (dish.status != DishStatus::Complete) {
            outcome.failure = Failure::InvalidDish;
            outcome.message = dish.message.empty() ? "这不是一道能出餐的菜" : dish.message;
            return outcome;
        }

        // 同菜品多张订单：剩余时间最少优先；相同则先出的先结算。
        Order* best = nullptr;
        for (auto& order : _orders) {
            if (!order.matches(dish.recipeId)) {
                continue;
            }
            if (best == nullptr || order.remaining() < best->remaining() ||
                (order.remaining() == best->remaining() && order.id() < best->id())) {
                best = &order;
            }
        }

        if (best == nullptr) {
            outcome.failure = Failure::NoMatchingOrder;
            outcome.message = "没有点这道菜的订单";
            return outcome;
        }

        const int baseGain = scoreFor(*best);
        best->complete();

        ++_combo;                                   // 成功交付 → 连击 +1（空池不清零）
        const int comboBonus = (_combo >= 2) ? (_combo - 1) * 2 : 0;
        const int gained = baseGain + comboBonus;

        _score += gained;
        ++_completed;

        outcome.accepted = true;
        outcome.orderId = best->id();
        outcome.score = gained;
        outcome.combo = _combo;
        outcome.message = "交付成功 +" + std::to_string(gained);
        if (comboBonus > 0) {
            outcome.message += "（连击 x" + std::to_string(_combo) + " +"
                             + std::to_string(comboBonus) + "）";
        }
        if (onOrderCompleted) {
            onOrderCompleted(*best);
        }
        return outcome;
    }

    double OrderManager::levelRemaining(double elapsedSeconds) const {
        const double remaining = _level.timeLimit - elapsedSeconds;
        return remaining > 0.0 ? remaining : 0.0;
    }

    bool OrderManager::levelFinished(double elapsedSeconds) const {
        return elapsedSeconds >= _level.timeLimit;
    }

    bool OrderManager::passed() const {
        return _score >= _level.targetScore;
    }

}  // namespace kitchen