#ifndef KITCHEN_PLAYER_H
#define KITCHEN_PLAYER_H

#include "cocos2d.h"
#include "common/KitchenContracts.h"

class Player : public cocos2d::Node {
public:
    bool init() override;
    void setFacing(cocos2d::Vec2 direction);
    cocos2d::Vec2 getFacing() const { return _facing; }
    kitchen::Item& heldItem() { return _heldItem; }
    const kitchen::Item& heldItem() const { return _heldItem; }
    void clearHeldItem() { _heldItem = kitchen::Item{}; }
    CREATE_FUNC(Player);

private:
    kitchen::Item _heldItem;
    cocos2d::Vec2 _facing = cocos2d::Vec2(0, 1);
    cocos2d::DrawNode* _arrow = nullptr;
};
#endif
