#ifndef KITCHEN_PLAYER_H
#define KITCHEN_PLAYER_H

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "order/LevelConfig.h"
#include <array>

// 玩家节点的位置表示脚底中心，四张人物图片共用同一个移动位置。
class Player : public cocos2d::Node { // 继承Node
public:
  // 预先加载四个方向的图片，移动时只切换显示，不反复读取文件。
  bool init() override;
  static Player *createForStage(const kitchen::KitchenStage &stage);

  // 根据移动方向同时更新交互朝向、人物图片和脚边箭头。
  void setFacing(cocos2d::Vec2 direction);
  // 返回当前朝向的一个副本，判断玩家是否面向工位
  cocos2d::Vec2 getFacing() const { return _facing; }
  cocos2d::Node *getHeldItemAnchor() const { return _heldItemAnchor; }

  // 保留一格持物接口，供角色、加工系统和订单系统继续共用
  // 返回可修改的引用，ysw可以通过它改变玩家拿着的东西
  kitchen::Item &heldItem() { return _heldItem; }
  // 返回只读引用，适合只查询、不修改的情况
  const kitchen::Item &heldItem() const { return _heldItem; }
  // 将手持物恢复默认状态
  void clearHeldItem() { _heldItem = kitchen::Item{}; }
  /*
  类型变为空手。
  原来的单份食材被清除。
  盘内食材列表被清空。
  脏盘标记恢复默认值。
  */

  CREATE_FUNC(Player);

private:
  // 数组下标分别对应正面、背面、左侧图、右侧图。
  enum ViewIndex { FrontView, BackView, LeftView, RightView, ViewCount };
  bool initForStage(const kitchen::KitchenStage &stage);
  void showView(ViewIndex index);

  std::array<cocos2d::Vec2, ViewCount> _heldOffsets{};
  std::array<int, ViewCount> _heldLayers{};

  cocos2d::Node *_heldItemAnchor = nullptr;
  kitchen::Item _heldItem;                     // 玩家当前持物
  cocos2d::Vec2 _facing = cocos2d::Vec2(0, 1); // 当前实际朝向
  cocos2d::DrawNode *_arrow = nullptr;         // 显示真实交互方向的黄色箭头
  std::array<cocos2d::Sprite *, ViewCount> _views{}; // 只有当前方向的图片可见
  cocos2d::Node *_missingView = nullptr; // 所选方向图片缺失时显示红框提示
  int _currentView = -1;                 // 当前显示哪一张图片
};

#endif
