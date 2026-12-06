#pragma once
#ifndef KITCHEN_ORDER_BACKEND_HOST_H
#define KITCHEN_ORDER_BACKEND_HOST_H

#include <memory>
#include <string>

#include "cocos2d.h"

class KitchenScene;

namespace kitchen {
    class RoundController;
    class KitchenSystem;
}

// 持有 B 的加工系统，并完成三件事：
//   1) 把 A 的交互回调接到 B；
//   2) 告诉 RoundController 谁是后端（从而注册订单提交回调）；
//   3) 每帧告诉 B “玩家现在站在哪个工位”。
class BackendHost : public cocos2d::Node {
public:
    static BackendHost* create(::KitchenScene* scene, kitchen::RoundController* controller);
    bool init(::KitchenScene* scene, kitchen::RoundController* controller);

    void update(float dt) override;

    kitchen::KitchenSystem* system() { return _system.get(); }

private:
    ::KitchenScene* _scene = nullptr;
    kitchen::RoundController* _controller = nullptr;
    std::unique_ptr<kitchen::KitchenSystem> _system;
};

#endif