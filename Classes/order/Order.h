#pragma once
#ifndef KITCHEN_ORDER_ORDER_H
#define KITCHEN_ORDER_ORDER_H

#include <string>

#include "order/LevelConfig.h"

namespace kitchen {

    enum class OrderState {
        Active = 0,
        Completed,
        Failed,
    };

    // 一张订单：什么菜、还剩多少秒、最后是什么结局。
    class Order {
    public:
        Order(int id, const OrderRecipeDef& recipe, double limitSeconds);

        int id() const { return _id; }
        const OrderRecipeDef& recipe() const { return _recipe; }

        double limit() const { return _limit; }
        double remaining() const { return _remaining; }
        double ratio() const;  // 剩余比例 0~1，画进度条用

        OrderState state() const { return _state; }
        bool isActive() const { return _state == OrderState::Active; }
        bool isFinished() const { return _state != OrderState::Active; }
        const std::string& failReason() const { return _failReason; }

        void tick(double dt);

        // 这张订单要不要这道菜（只有活动中的订单才匹配）。
        bool matches(const std::string& recipeId) const;

        void complete();
        void fail(const std::string& reason);

    private:
        int _id;
        OrderRecipeDef _recipe;
        double _limit;
        double _remaining;
        OrderState _state = OrderState::Active;
        std::string _failReason;
    };

}  // namespace kitchen

#endif