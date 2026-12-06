#pragma once
#ifndef KITCHEN_ORDER_RESULT_LAYER_H
#define KITCHEN_ORDER_RESULT_LAYER_H

#include "cocos2d.h"

namespace kitchen {

    class RoundController;

    // 结算面板：分数、目标、达标与否、完成/超时单数、重开/返回。
    class ResultLayer : public cocos2d::Layer {
    public:
        static ResultLayer* create(RoundController* controller);
        bool initWithController(RoundController* controller);

    private:
        void onRestart();
        void onBackToMenu();

        RoundController* _controller = nullptr;
    };

}  // namespace kitchen

#endif