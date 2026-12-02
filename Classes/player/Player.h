#ifndef KITCHEN_PLAYER_H
#define KITCHEN_PLAYER_H

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include <array>

// 玩家节点的位置表示脚底中心，四张人物图片共用同一个移动位置。
class Player : public cocos2d::Node {
public:
    // 预先加载四个方向的图片，移动时只切换显示，不反复读取文件。
    bool init() override;

    // 根据移动方向同时更新交互朝向、人物图片和脚边箭头。
    void setFacing(cocos2d::Vec2 direction);
    cocos2d::Vec2 getFacing() const { return _facing; }

    // 保留一格持物接口，供角色、加工系统和订单系统继续共用。
    kitchen::Item& heldItem() { return _heldItem; }
    const kitchen::Item& heldItem() const { return _heldItem; }
    void clearHeldItem() { _heldItem = kitchen::Item{}; }

    CREATE_FUNC(Player);

private:
    // 数组下标分别对应正面、背面、左侧图、右侧图。
    enum ViewIndex { FrontView, BackView, LeftView, RightView, ViewCount };
    void showView(ViewIndex index);

    kitchen::Item _heldItem;  // 当前持物，与换图逻辑分开保存。
    cocos2d::Vec2 _facing = cocos2d::Vec2(0, 1);  // 沿用原工程面向上方的初始方向。
    cocos2d::DrawNode* _arrow = nullptr;  // 显示真实交互方向的黄色箭头。
    std::array<cocos2d::Sprite*, ViewCount> _views{};  // 只有当前方向的图片可见。
    cocos2d::Node* _missingView = nullptr;  // 所选方向图片缺失时显示红框提示。
    int _currentView = -1;  // 避免每一帧重复设置相同的显示状态。
};

#endif
