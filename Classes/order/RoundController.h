#pragma once
#ifndef KITCHEN_ORDER_ROUND_CONTROLLER_H
#define KITCHEN_ORDER_ROUND_CONTROLLER_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "cocos2d.h"

#include "common/KitchenContracts.h"
#include "order/LevelConfig.h"
#include "order/OrderManager.h"

class KitchenScene;  // A 的场景（全局命名空间）

namespace kitchen {

    // 全局唯一时钟 + 状态机。挂在 KitchenScene 下，每帧最先执行。
    class RoundController : public cocos2d::Node {
    public:
        enum class State { Idle, Playing, Paused, Ended };

        static RoundController* create(::KitchenScene* scene, const LevelDef& level);
        bool init(::KitchenScene* scene, const LevelDef& level);

        void startRound();     // 开局（也用于重开）
        void pauseGame();
        void resumeGame();
        void restartRound();
        void endLevel();

        void setBackend(IKitchenSystem* backend);          // B 后接入了再传
        ActionResult submitDish(const DishResult& dish);  // 供 B 的出餐口回调

        const GameFrame& frame() const { return _frame; }
        OrderManager& orders() { return _orders; }
        const OrderManager& orders() const { return _orders; }
        const LevelDef& level() const { return _level; }

        State state() const { return _state; }
        bool isPlaying() const { return _state == State::Playing; }
        bool isPaused() const { return _state == State::Paused; }
        bool isEnded() const { return _state == State::Ended; }

        void update(float dt) override;

        std::function<void()> onStateChanged;
        std::function<void(int score, bool passed)> onLevelEnded;
        std::function<void(const SubmitOutcome&)> onDelivered;

    private:
        void notifyStateChanged();
        void installSubmitHandler();

        ::KitchenScene* _scene = nullptr;
        LevelDef _level;
        OrderManager _orders;
        GameFrame _frame;
        IKitchenSystem* _backend = nullptr;
        State _state = State::Idle;
        bool _endedNotified = false;
    };

}  // namespace kitchen

#endif