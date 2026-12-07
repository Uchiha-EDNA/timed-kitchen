#pragma once

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "world/KitchenLayout.h"
#include <string>
// 定义了一个负责显示餐盘的类：在地图上画两堆干净盘，也在厨师身上画手持盘
//  把共用库存画成两个盘堆，并在角色身上显示实际持有的餐盘。
class PlateStackView {
public:
  // 把绘图节点挂到厨师和地图上
  void mount(cocos2d::Node *world, cocos2d::Node *heldItemAnchor,
             float mapHeight) {
    _mapHeight = mapHeight;                // 保存地图高度，用来转换地图的纵坐标
    _stacks = cocos2d::DrawNode::create(); // 用来画地图上的两堆盘子
    _counterPlates = cocos2d::Node::create(); // 集中管理台面餐盘图形的父节点
    // 放盘子相当于把那只盘子的图形添加到这个父节点下面，同时用emptyArea的编号识别
    _heldPlate = cocos2d::DrawNode::create(); // 用来画厨师手上的盘子
    // 父节点不同
    world->addChild(_stacks,
                    1); // 画在stack上的盘堆使用地图坐标，留在各自的台面位置
    world->addChild(_counterPlates, 1);
    heldItemAnchor->addChild(
        _heldPlate); // 使用角色自己的坐标，角色移动时盘子会一起移动
    // 1 和 3
    // 是节点在各自父节点下的绘制层级。它们用于和同一个父节点下的其他子节点排前后
  }
  // cleanPlateCount 接收加工系统提供的干净盘总数
  void reset(int cleanPlateCount) { // 根据有的干净盘子数量重新分堆
    _shown[0] = (cleanPlateCount + 1) / 2;
    _shown[1] = cleanPlateCount / 2;
    redrawStacks();                 // 根据分好的数画盘堆
    drawHeldPlate(kitchen::Item{}); // 默认空物品刷新
    if (_counterPlates) {
      _counterPlates->removeAllChildren();
    }
  }

  // 按工位编号刷新该台面上的盘子。其他台面的图形保留。
  void syncCounterPlate(const kitchen::Station &station,
                        const kitchen::Item &item) {
    if (!_counterPlates)
      return;

    if (auto *oldPlate = _counterPlates->getChildByName(station.id))
      _counterPlates->removeChild(oldPlate);
    if (item.kind != kitchen::ItemKind::Plate)
      return;

    // 已解析的台面轮廓使用地图坐标。取顶点平均值，盘子落在台面中间。
    cocos2d::Vec2 center(station.bounds.x + station.bounds.width / 2.0f,
                         station.bounds.y + station.bounds.height / 2.0f);
    // 有台面轮廓时，用顶点的平均坐标作为盘子中心
    if (!station.outline.empty()) {
      center = cocos2d::Vec2::ZERO;
      for (const auto &vertex : station.outline)
        center += cocos2d::Vec2(vertex.x, vertex.y);
      center *= 1.0f / static_cast<float>(station.outline.size());
    }
    float radius = 28.0f;
    if (station.kind == "servingArea") {
      // 当前日式地图的木托盘中心，纵坐标从图片坐标转换为地图坐标。
      center = cocos2d::Vec2(1450.0f, _mapHeight - 487.0f);
      radius = 23.0f;
    }
    auto *plate = cocos2d::DrawNode::create();
    plate->setName(station.id);
    drawPlate(plate, center, radius, item.dirtyPlate);
    _counterPlates->addChild(plate);
  }

  // 查询当前盘堆是否已空
  bool isEmptySource(const std::string &stationId) const {
    const int index = stackIndex(stationId); // 将工位编号转化为_shown的数组下标
    return index >= 0 && _shown[index] == 0;
  }

  // 交互成功后，用加工系统实际产生的库存变化更新画面。
  void sync(int stockPlateCount, const std::string &stationId,
            const kitchen::Item &heldItem) {
    // 水槽和台面的拾取、放置也需要更新厨师手里的盘子。
    drawHeldPlate(heldItem);

    // 只有取盘口的交互才更新盘堆数量。
    const int stationIndex = stackIndex(stationId);
    if (stationIndex < 0)
      return;

    const int change = stockPlateCount - (_shown[0] + _shown[1]);
    if (change != 0) {
      // 每次取盘或还盘只更新当前操作的那一摞。
      _shown[stationIndex] += change;
      redrawStacks();
    } else if (change < 0) {
      const int requested = -change;
      const int takenHere =
          _shown[stationIndex] < requested ? _shown[stationIndex] : requested;
      _shown[stationIndex] -= takenHere;
      _shown[1 - stationIndex] -= requested - takenHere;
      redrawStacks();
    }
  }

private:
  static int stackIndex(const std::string &stationId) {
    if (stationId == "plate_01")
      return 0;
    if (stationId == "plate_02")
      return 1;
    return -1;
  }

  // 从下往上画盘底、盘沿和盘心，叠放时能看见每只盘子的边缘。
  static void drawPlate(cocos2d::DrawNode *node, cocos2d::Vec2 center,
                        float radius, bool dirty = false) {
    using cocos2d::Color4F;
    using cocos2d::Vec2;
    node->drawSolidCircle(center - Vec2(0.0f, 3.0f), radius, 0, 32, 1.0f, 0.54f,
                          Color4F(0.50f, 0.34f, 0.24f, 1.0f));
    node->drawSolidCircle(center, radius, 0, 32, 1.0f, 0.54f,
                          Color4F(1.0f, 0.94f, 0.85f, 1.0f));
    const Color4F inner = dirty ? Color4F(0.68f, 0.56f, 0.41f, 1.0f)
                                : Color4F(0.91f, 0.82f, 0.72f, 1.0f);
    node->drawSolidCircle(center + Vec2(0.0f, 1.0f), radius * 0.79f, 0, 32,
                          1.0f, 0.50f, inner);
  }

  void redrawStacks() {
    if (!_stacks)
      return;
    _stacks->clear();
    using cocos2d::Color4F;
    using cocos2d::Vec2;
    // 两个坐标是底层盘的中心。Y 从原图的左上原点转换为地图的左下原点。
    const Vec2 bases[] = {Vec2(1340.0f, _mapHeight - 367.0f),
                          Vec2(1451.0f, _mapHeight - 707.0f)};
    const float radii[] = {35.0f, 42.0f};
    for (int index = 0; index < 2; ++index) {
      if (_shown[index] == 0)
        continue;
      _stacks->drawSolidCircle(bases[index] - Vec2(0.0f, 4.0f),
                               radii[index] + 2.0f, 0, 32, 1.0f, 0.55f,
                               Color4F(0.24f, 0.13f, 0.07f, 0.35f));
      for (int layer = 0; layer < _shown[index]; ++layer) {
        drawPlate(_stacks, bases[index] + Vec2(0.0f, 7.0f * layer),
                  radii[index]);
      }
    }
  }

  void drawHeldPlate(const kitchen::Item &heldItem) {
    if (!_heldPlate)
      return;
    _heldPlate->clear();
    if (heldItem.kind == kitchen::ItemKind::Plate) {
      // 相对于厨师脚底的位置，跟着角色节点一起移动。
      drawPlate(_heldPlate, cocos2d::Vec2::ZERO, 26.0f, heldItem.dirtyPlate);
    }
  }

  cocos2d::DrawNode *_stacks = nullptr;
  cocos2d::Node *_counterPlates = nullptr;
  cocos2d::DrawNode *_heldPlate = nullptr;
  float _mapHeight = 0.0f;
  int _shown[2] = {0, 0}; // 两堆在画面上的数量，合计与 B 的共用库存相同。
};