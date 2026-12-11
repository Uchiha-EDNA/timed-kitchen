#pragma once

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "cooking/RecipeBook.h"
#include "scene/IngredientSprites.h"
#include "world/KitchenLayout.h"
#include <array>
#include <cstddef>
#include <string>
#include <vector>
// 定义了一个负责显示餐盘的类：在地图上画两堆干净盘，也在厨师身上画手持盘
//  把共用库存画成两个盘堆，并在角色身上显示实际持有的餐盘。
/*
* 精灵节点（Sprite）是 Cocos2d-x 用来把图片画到游戏里的对象
  PNG 提供外观，Sprite 负责把它画在哪里、画多大，以及要不要旋转
*/
class PlateStackView {
public:
  // 把绘图节点挂到厨师和地图上
  void mount(cocos2d::Node *world, cocos2d::Node *heldItemAnchor,
             const kitchen::KitchenLayout &layout,
             cocos2d::Node *secondHeldItemAnchor = nullptr) {
    for (const auto &station : layout.stations) {
      if (station.kind == "plate") {
        const float radius =
            station.itemRadius > 0 ? station.itemRadius : 34.0f;
        _plateStacks.push_back({station.id, stationCenter(station), radius, 0});
      }
    }
    _stacks = cocos2d::DrawNode::create();    // 用来画地图上的两堆盘子
    _counterPlates = cocos2d::Node::create(); // 集中管理台面餐盘图形的父节点
    // 放盘子相当于把那只盘子的图形添加到这个父节点下面，同时用emptyArea的编号识别
    // 父节点不同
    world->addChild(_stacks,
                    1); // 画在stack上的盘堆使用地图坐标，留在各自的台面位置
    world->addChild(_counterPlates, 1);
    const std::array<cocos2d::Node *, 2> anchors = {heldItemAnchor,
                                                    secondHeldItemAnchor};
    for (std::size_t i = 0; i < anchors.size(); ++i) {
      if (anchors[i]) {
        _heldVisuals[i] = cocos2d::DrawNode::create();
        anchors[i]->addChild(_heldVisuals[i]);
      }
    }
    // 每个节点的层级相对于各自的父节点。
  }
  // cleanPlateCount 接收加工系统提供的干净盘总数
  void reset(int cleanPlateCount) { // 根据有的干净盘子数量重新分堆
    const int count = static_cast<int>(_plateStacks.size());
    for (int i = 0; i < count; ++i)
      _plateStacks[i].shown =
          cleanPlateCount / count + (i < cleanPlateCount % count);
    redrawStacks(); // 根据分好的数画盘堆
    for (std::size_t i = 0; i < _heldVisuals.size(); ++i)
      refreshHeldVisual(i, kitchen::Item{});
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
    const auto center = stationCenter(station);
    if (item.kind == kitchen::ItemKind::Cup) {
      if (auto *cup = kitchen::ingredientSprites::createCup(item)) {
        cup->setName(station.id); // 按station.id删除旧图的代码
        cup->setAnchorPoint(cocos2d::Vec2(0.5f, 0.0f)); // 将杯底落在台面中心
        cup->setPosition(center);
        _counterPlates->addChild(cup);
      }
      return;
    }
    if (item.kind == kitchen::ItemKind::Ingredient) {
      auto *ingredient = kitchen::ingredientSprites::createFitted(
          item.ingredient, cocos2d::Size(48.0f, 36.0f));
      if (ingredient) {
        ingredient->setName(station.id);
        ingredient->setPosition(center);
        _counterPlates->addChild(ingredient);
      }
      return;
    }
    if (item.kind != kitchen::ItemKind::Plate)
      return;

    const float radius = station.itemRadius > 0 ? station.itemRadius : 28.0f;
    auto *plate = cocos2d::DrawNode::create();
    plate->setName(station.id);
    plate->setPosition(center);
    drawOccupiedPlate(plate, radius, item);
    _counterPlates->addChild(plate);
  }

  // 砧板从后台读出实际存放的食材。贴图相同的帧复用已有节点。
  void syncStationItem(const kitchen::Station &station,
                       const kitchen::Item &item) {
    if (!_counterPlates)
      return;
    const bool isCup = item.kind == kitchen::ItemKind::Cup;
    const char *path = nullptr;
    if (isCup) {
      path = kitchen::ingredientSprites::cupTexturePath(item);
    } else if (item.kind == kitchen::ItemKind::Ingredient) {
      path = kitchen::ingredientSprites::texturePath(item.ingredient);
    }
    if (auto *previous = _counterPlates->getChildByName(station.id)) {
      if (path && previous->getChildByName(path))
        return;
      _counterPlates->removeChild(previous);
    }
    if (!path)
      return;
    // 新增尺寸判断
    // station.itemRadius 是工位为物品显示设置的参考半径
    // JSON 里，"item_display": [x, y, radius] 的第三个值会存到这里
    // 没有配置时，默认是 0
    const bool hasDisplayPosition =
        station.itemRadius > 0.0f; // 判断这个工位有没有自定义显示配置
    // 计算贴图的宽高上限
    const cocos2d::Size limit = hasDisplayPosition // 有无自定义配置
                                    ? cocos2d::Size(station.itemRadius * 2.0f,
                                                    station.itemRadius * 1.2f)
                                    : cocos2d::Size(62.0f, 39.0f);
    // 根据食材和尺寸创建
    auto *sprite = isCup
                       ? kitchen::ingredientSprites::createCup(item)
                       : kitchen::ingredientSprites::createFitted(path, limit);
    if (!sprite)
      return;

    auto *display = cocos2d::Node::create();
    display->setName(station.id);
    if (hasDisplayPosition) { // 有自定义的配置
      // 煎锅炸锅使用JSON中定义的几何中心
      display->setPosition(stationCenter(station));
    } else {
      display->setPosition(
          cocos2d::Vec2(station.bounds.x + station.bounds.width * 0.5f,
                        station.bounds.y + station.bounds.height * 0.60f));
    }
    if (isCup)
      sprite->setAnchorPoint(cocos2d::Vec2(0.5f, 0.0f));
    sprite->setName(path);
    display->addChild(sprite);
    _counterPlates->addChild(display);
  }

  // 查询当前盘堆是否已空
  bool isEmptySource(const std::string &stationId) const {
    for (const auto &stack : _plateStacks) {
      if (stack.stationId == stationId)
        return stack.shown == 0;
    }
    return false;
  }

  // 只在实际取盘或归还后更新对应的盘堆。
  void sync(int stockPlateCount, const std::string &stationId,
            const kitchen::Item &heldItem, std::size_t playerIndex = 0) {
    refreshHeldVisual(playerIndex, heldItem);
    int displayed = 0;
    for (const auto &stack : _plateStacks)
      displayed += stack.shown;
    const int change = stockPlateCount - displayed;
    if (change == 0)
      return;
    for (auto &stack : _plateStacks) {
      if (stack.stationId == stationId) {
        stack.shown += change;
        redrawStacks();
        return;
      }
    }
  }

private:
  struct PlateStack {
    std::string stationId;
    cocos2d::Vec2 center;
    float radius;
    int shown;
  };

  static cocos2d::Vec2 stationCenter(const kitchen::Station &station) {
    if (station.itemRadius > 0)
      return cocos2d::Vec2(station.itemDisplay.x, station.itemDisplay.y);
    if (station.outline.empty()) {
      return cocos2d::Vec2(station.bounds.x + station.bounds.width / 2.0f,
                           station.bounds.y + station.bounds.height / 2.0f);
    }
    auto center = cocos2d::Vec2::ZERO;
    for (const auto &point : station.outline)
      center += cocos2d::Vec2(point.x, point.y);
    return center * (1.0f / static_cast<float>(station.outline.size()));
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
    for (const auto &stack : _plateStacks) {
      if (stack.shown == 0)
        continue;
      _stacks->drawSolidCircle(stack.center - Vec2(0.0f, 4.0f),
                               stack.radius + 2.0f, 0, 32, 1.0f, 0.55f,
                               Color4F(0.24f, 0.13f, 0.07f, 0.35f));
      for (int layer = 0; layer < stack.shown; ++layer) {
        drawPlate(_stacks, stack.center + Vec2(0.0f, 7.0f * layer),
                  stack.radius);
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
  // 先画盘子，再根据plate.contents绘制盘子里的内容
  static void drawOccupiedPlate(cocos2d::DrawNode *node, float radius,
                                const kitchen::Item &plate) {
    using cocos2d::Size;
    using cocos2d::Vec2;
    drawPlate(node, Vec2::ZERO, radius, plate.dirtyPlate);

    const std::size_t count = plate.contents.size(); // 盘子里有几份食材
    if (count == 0 || drawSalmonSushi(node, radius, plate))
      return;
    // 确认盘子里是一个完整的hamburger
    if (count == 2) {
      // inspect(plate) 检查盘中食材，得到识别结果 dish
      const auto dish = kitchen::RecipeBook{}.inspect(plate);
      if (dish.status == kitchen::DishStatus::Complete &&
          dish.recipeId == "burger") {
        // 汉堡的Sprite指针
        auto *burger = kitchen::ingredientSprites::createFitted(
            "ingredients/beef-bun.png", Size(radius * 1.60f, radius * 1.65f));
        if (burger) {
          burger->setAnchorPoint(Vec2(0.5f, 0.0f));
          burger->setPosition(Vec2(0.0f, -radius * 0.23f));
          node->addChild(burger, 1);
          return; // 避免后面再画一遍牛肉和面包胚
        }
      }
    }
    const std::size_t columns = count == 1 ? 1 : 2;
    const std::size_t rows = (count - 1) / columns + 1;
    const float slotWidth = radius * 1.56f / static_cast<float>(columns);
    const float slotHeight = radius * 0.72f / static_cast<float>(rows);
    const Size limit(slotWidth * 0.92f, slotHeight * 0.95f);
    for (std::size_t i = 0; i < count; ++i) {
      const auto &ingredient = plate.contents[i];
      // 检查盘子里只有一份食材，且这份食材就是面包胚
      const bool singleBread =
          count == 1 && ingredient.id == kitchen::IngredientId::Bread;
      const Size itemLimit =
          singleBread ? Size(radius * 1.28f, radius * 1.02f) : limit;

      auto *sprite =
          kitchen::ingredientSprites::createFitted(ingredient, itemLimit);
      if (!sprite)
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

  void refreshHeldVisual(std::size_t playerIndex,
                         const kitchen::Item &heldItem) {
    auto *heldVisual = _heldVisuals[playerIndex];
    if (!heldVisual) // 厨师是否有持物节点
      return;
    heldVisual->clear();
    heldVisual->removeAllChildren();
    if (heldItem.kind == kitchen::ItemKind::Plate) {
      drawOccupiedPlate(heldVisual, 26.0f, heldItem);
    } else if (heldItem.kind ==
               kitchen::ItemKind::Cup) { // 判断厨师手里拿着的是否是杯子
      // 创建杯子的精灵节点，再检查返回的指针
      if (auto *cup = kitchen::ingredientSprites::createCup(heldItem))
        heldVisual->addChild(cup, 1);
      // 1 是杯子在 手持节点内部的绘制层级，用来决定它和其他子节点谁先画
    } else if (heldItem.kind == kitchen::ItemKind::Ingredient) {
      // 食材直接画在现有持物挂点上，沿用角色朝向和遮挡。
      auto *sprite = kitchen::ingredientSprites::createFitted(
          heldItem.ingredient, cocos2d::Size(48.0f, 36.0f));
      if (sprite)
        heldVisual->addChild(sprite, 1);
    }
  }

  cocos2d::DrawNode *_stacks = nullptr;
  cocos2d::Node *_counterPlates = nullptr;
  std::array<cocos2d::DrawNode *, 2> _heldVisuals{};
  std::vector<PlateStack> _plateStacks; // 位置与工位编号随地图加载。
};