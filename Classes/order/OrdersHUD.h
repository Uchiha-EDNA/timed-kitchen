#pragma once
#ifndef KITCHEN_ORDER_ORDERS_HUD_H
#define KITCHEN_ORDER_ORDERS_HUD_H

#include <map>
#include <string>

#include "cocos2d.h"

namespace kitchen {

    class RoundController;
    class Order;

    // 只负责显示：订单卡片、分数、关卡倒计时、提示。
    class OrdersHUD : public cocos2d::Layer {
    public:
        CREATE_FUNC(OrdersHUD);
        bool init() override;

        void bind(RoundController* controller);
        void update(float dt) override;

    private:
        struct CardWidgets {
            cocos2d::Node* root = nullptr;
            cocos2d::Label* timeLabel = nullptr;
            cocos2d::LayerColor* bar = nullptr;
        };

        CardWidgets createCard(const Order& order);
        void placeCard(CardWidgets& card, int index);
        void refreshCard(CardWidgets& card, const Order& order);
        void updateStatus();
        void showToast(const std::string& text);

        RoundController* _controller = nullptr;
        std::map<int, CardWidgets> _cards;

        cocos2d::Label* _scoreLabel = nullptr;
        cocos2d::Label* _timeLabel = nullptr;
        cocos2d::Label* _toast = nullptr;
        float _toastLeft = 0.0f;
        bool _resultShown = false;
    };

}  // namespace kitchen

#endif