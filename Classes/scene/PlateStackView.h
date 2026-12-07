#pragma once

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "scene/IngredientSprites.h"
#include "world/KitchenLayout.h"
#include <cstddef>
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
    _heldVisual = cocos2d::DrawNode::create(); // 用来显示厨师手上的食材或盘子
    // 父节点不同
    world->addChild(_stacks,
                    1); // 画在stack上的盘堆使用地图坐标，留在各自的台面位置
    world->addChild(_counterPlates, 1);
    heldItemAnchor->addChild(
        _heldVisual); // 使用角色自己的坐标，角色移动时盘子会一起移动
    // 1 和 3
    // 是节点在各自父节点下的绘制层级。它们用于和同一个父节点下的其他子节点排前后
  }
  // cleanPlateCount 接收加工系统提供的干净盘总数
  void reset(int cleanPlateCount) { // 根据有的干净盘子数量重新分堆
    _shown[0] = (cleanPlateCount + 1) / 2;
    _shown[1] = cleanPlateCount / 2;
    redrawStacks();                     // 根据分好的数画盘堆
    refreshHeldVisual(kitchen::Item{}); // 默认空物品刷新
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
    plate->setPosition(center);
    drawOccupiedPlate(plate, radius, item);
    _counterPlates->addChild(plate);
  }

  // 砧板从后台读出实际存放的食材。贴图相同的帧复用已有节点。
  void syncCutBoard(const kitchen::Station &station,
                    const kitchen::Item &item) {
    if (!_counterPlates)
      return;

    const char *path =
        item.kind == kitchen::ItemKind::Ingredient
            ? kitchen::ingredientSprites::texturePath(item.ingredient)
            : nullptr;
    if (auto *previous = _counterPlates->getChildByName(station.id)) {
      if (path && previous->getChildByName(path))
        return;
      _counterPlates->removeChild(previous);
    }
    if (!path)
      return;

    auto *sprite = kitchen::ingredientSprites::createFitted(
        item.ingredient, cocos2d::Size(62.0f, 39.0f));
    if (!sprite)
      return;

    auto *display = cocos2d::Node::create();
    display->setName(station.id);
    display->setPosition(
        cocos2d::Vec2(station.bounds.x + station.bounds.width * 0.5f,
                      station.bounds.y + station.bounds.height * 0.60f));
    sprite->setName(path);
    display->addChild(sprite);
    _counterPlates->addChild(display);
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
    refreshHeldVisual(heldItem);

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

  // 两种食材各一份时按寿司摆放，食材加入顺序不影响图层。
  static bool drawSalmonSushi(cocos2d::DrawNode *node, float radius,
                              const kitchen::Item &plate) {
    if (plate.contents.size() != 2)
      return false;

    const kitchen::Ingredient *rice = nullptr;
    const kitchen::Ingredient *salmon = nullptr;
    for (const auto &ingredient : plate.contents) {
      if (ingredient.id == kitchen::IngredientId::Rice &&
          ingredient.state == kitchen::IngredientState::Cooked) {
        rice = &ingredient;
      } else if (ingredient.id == kitchen::IngredientId::Salmon &&
                 ingredient.state == kitchen::IngredientState::Cut) {
        salmon = &ingredient;
      }
    }
    if (!rice || !salmon)
      return false;

    using cocos2d::Size;
    auto *base = kitchen::ingredientSprites::createFitted(
        *rice, Size(radius * 1.05f, radius * 0.64f));
    auto *topping = kitchen::ingredientSprites::createFitted(
        *salmon, Size(radius * 0.93f, radius * 0.56f));
    if (!base || !topping)
      return false;

    // 共用盘中央的横坐标，鱼略往上移并覆盖饭团上半部。
    base->setPosition(cocos2d::Vec2::ZERO);
    topping->setPosition(cocos2d::Vec2(0.0f, radius * 0.30f));
    node->addChild(base, 1);
    node->addChild(topping, 2);
    return true;
  }

  // 盘心为局部原点。食材画在盘沿内，跟随盘子节点移动。
  static void drawOccupiedPlate(cocos2d::DrawNode *node, float radius,
                                const kitchen::Item &plate) {
    using cocos2d::Size;
    using cocos2d::Vec2;
    drawPlate(node, Vec2::ZERO, radius, plate.dirtyPlate);

    const std::size_t count = plate.contents.size();
    if (count == 0)
      return;

    const std::size_t columns = count == 1 ? 1 : 2;
    const std::size_t rows = (count - 1) / columns + 1;
    const float slotWidth = radius * 1.56f / static_cast<float>(columns);
    const float slotHeight = radius * 0.72f / static_cast<float>(rows);
    const Size limit(slotWidth * 0.92f, slotHeight * 0.95f);
    for (std::size_t i = 0; i < count; ++i) {
      auto *sprite =
          kitchen::ingredientSprites::createFitted(plate.contents[i], limit);
      if (count == 0 || drawSalmonSushi(node, radius, plate))
        continue;

      const std::size_t row = i / columns;
      const std::size_t remaining = count - row * columns;
      const std::size_t rowCount = remaining < columns ? remaining : columns;
      const float x = (static_cast<float>(i % columns) -
                       static_cast<float>(rowCount - 1) / 2.0f) *
                      slotWidth;
      const float y = radius * 0.10f + (static_cast<float>(rows - 1) / 2.0f -
                                        static_cast<float>(row)) *
                                           slotHeight;
      sprite->setPosition(Vec2(x, y));
      node->addChild(sprite, 1);
    }
  }

  void refreshHeldVisual(const kitchen::Item &heldItem) {
    if (!_heldVisual)
      return;
    _heldVisual->clear();
    _heldVisual->removeAllChildren();
    if (heldItem.kind == kitchen::ItemKind::Plate) {
      drawOccupiedPlate(_heldVisual, 26.0f, heldItem);
    } else if (heldItem.kind == kitchen::ItemKind::Ingredient) {
      // 食材直接画在现有持物挂点上，沿用角色朝向和遮挡。
      auto *sprite = kitchen::ingredientSprites::createFitted(
          heldItem.ingredient, cocos2d::Size(48.0f, 36.0f));
      if (sprite)
        _heldVisual->addChild(sprite, 1);
    }
  }

  cocos2d::DrawNode *_stacks = nullptr;
  cocos2d::Node *_counterPlates = nullptr;
  cocos2d::DrawNode *_heldVisual = nullptr;
  float _mapHeight = 0.0f;
  int _shown[2] = {0, 0}; // 两堆在画面上的数量，合计与 B 的共用库存相同。
};