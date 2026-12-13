#include "order/LevelConfig.h"

namespace kitchen {
namespace {
// sjy是大懒虫！
// ============================================================
// 已确定的菜谱
// 想加新国家的菜，步骤是：
//   1. 先让 B 在 common/RecipeDefinitions.h 里加 recipeId 与配方；
//   2. 再在这里定义一个 OrderRecipeDef；
//   3. 最后把它加进对应关卡的 pool。
// 在自己这边先写 id 而 B 没实现，会导致该订单永远无法交付。
// ============================================================
// JAPAN（第一关）
const OrderRecipeDef kSalmon{"salmon", "三文鱼", "切配三文鱼 -> 装盘", 10};
const OrderRecipeDef kSalmonSushi{"salmon_sushi", "三文鱼寿司",
                                  "切三文鱼 + 煮米饭 -> 装盘", 14};
// ---- 美式（第二关）----
const OrderRecipeDef kBurger{"burger", "汉堡", "煎牛肉 + 面包 -> 装盘", 14};
const OrderRecipeDef kCola{"cola", "可乐", "取杯 + 饮料机接满", 8};
const OrderRecipeDef kFriedChicken{"fried_chicken", "炸鸡",
                                   "鸡肉 -> 深炸锅 -> 装盘", 12};
// CHINA!!（第三关）
const OrderRecipeDef kHerbalTea{"herbal_tea", "凉茶", "取杯 -> 饮料机接凉茶",
                                8};
const OrderRecipeDef kStirFriedBeef{"stir_fried_beef", "炒牛肉",
                                    "生牛肉 -> 砧板 -> 炒锅 -> 装盘", 14};
const OrderRecipeDef kEggRice{"scrambled_egg_rice", "滑蛋饭",
                              "炒鸡蛋 + 煮米饭 -> 装盘", 16};

} // namespace

const KitchenStage &japaneseKitchen() {
  static const KitchenStage stage{
      "maps/japanese-kitchen-no-plates.png",
      "maps/japanese-kitchen-layout.json",
      {{{"characters/chef-front.png", 126, 1420, 501.5f, 0, 79, 3},
        {"characters/chef-back.png", 125, 1415, 505.5f, 55, 82, 0},
        {"characters/chef-left.png", 120, 1420, 466, -41, 76, 3},
        {"characters/chef-right.png", 128, 1417, 510, 44, 76, 3}}}};
  return stage;
}

std::vector<LevelDef> defaultLevels() {
  std::vector<LevelDef> levels;

  // ---- 第一关：日式，两种菜 ----
  LevelDef first;
  first.index = 0;
  first.id = "level_1";
  first.title = "第一关：日式厨房";
  first.cuisine = "日式";
  first.timeLimit = 120.0;
  first.targetScore = 70;
  first.maxActiveOrders = 2;
  first.spawnInterval = 10.0;
  first.orderTimeLimit = 45.0;
  first.pool = {kSalmon, kSalmonSushi};
  first.stage = japaneseKitchen();
  first.stage.secondChef = {
      {{"characters/japanese-chef-02/front.png", 135, 1467, 504.5f, 0, 79, 3},
       {"characters/japanese-chef-02/back.png", 133, 1454, 504.5f, 55, 82, 0},
       {"characters/japanese-chef-02/left.png", 129, 1455, 472.0f, -41, 76, 3},
       {"characters/japanese-chef-02/right.png", 129, 1438, 510.0f, 44, 76,
        3}}};
  first.stage.secondSpawn = {920.0f, 605.0f};
  first.country = u8"日本";
  first.difficultyText = u8"★";
  first.tutorial = true;
  first.latitude = 36.0f;
  first.longitude = 138.0f;
  levels.push_back(first);

  // 美式厨房先提供自由练习，订单池待美式菜谱确定后配置。
  // 美式厨房：汉堡 / 可乐 / 炸鸡
  LevelDef second;
  second.index = 1;
  second.id = "level_2";
  second.title = "第二关：美式厨房";
  second.cuisine = "美式";
  second.timeLimit = 150.0;
  second.targetScore = 100; // 三道菜平均 ~11 分，先按 100 试手感
  second.maxActiveOrders = 3;
  second.spawnInterval = 8.0;
  second.orderTimeLimit = 40.0;
  second.pool = {kBurger, kCola, kFriedChicken};
  second.stage = {
      "maps/american-kitchen-no-plates.png",
      "maps/american-kitchen-layout.json",
      {{{"characters/american-chef/front.png", 98, 1471, 509.5f, 0, 79, 3},
        {"characters/american-chef/back.png", 99, 1465, 509, 55, 82, 0},
        {"characters/american-chef/left.png", 99, 1462, 447.5f, -41, 76, 3},
        {"characters/american-chef/right.png", 102, 1466, 515.5f, 44, 76, 3}}}};
  second.stage.secondChef = {
      {{"characters/american-chef-02/front.png", 124, 1475, 509.0f, 0, 79, 3},
       {"characters/american-chef-02/back.png", 119, 1474, 508.5f, 55, 82, 0},
       {"characters/american-chef-02/left.png", 117, 1463, 476.0f, -41, 76, 3},
       {"characters/american-chef-02/right.png", 120, 1466, 515.0f, 44, 76,
        3}}};
  second.stage.secondSpawn = {764.0f, 495.0f};
  second.country = u8"美国";
  second.difficultyText = u8"★★";
  second.latitude = 39.0f;
  second.longitude = -98.0f;

  levels.push_back(second);

  // 第三关在配置场景资源后由同一个菜单入口加载。
  LevelDef third;
  third.index = 2;
  third.id = "level_3";
  third.title = "第三关：中式厨房";
  third.cuisine = "中式";
  third.timeLimit = 180.0;
  third.targetScore = 160;
  third.maxActiveOrders = 3;
  third.spawnInterval = 6.0;
  third.orderTimeLimit = 35.0;
  third.pool = {kHerbalTea, kStirFriedBeef, kEggRice};
  third.stage = {
      "maps/chinese-kitchen-no-plates.png",
      "maps/chinese-kitchen-layout.json",
      {{{"characters/chinese-chef/front.png", 80, 1449, 509, 0, 79, 3},
        {"characters/chinese-chef/back.png", 81, 1447, 511.5f, 55, 82, 0},
        {"characters/chinese-chef/left.png", 79, 1445, 475, -41, 76, 3},
        {"characters/chinese-chef/right.png", 72, 1445, 510.5f, 44, 76, 3}}}};
  third.stage.secondChef = {
      {{"characters/chinese-chef-02/front.png", 111, 1488, 510.5f, 0, 79, 3},
       {"characters/chinese-chef-02/back.png", 106, 1489, 510.0f, 55, 82, 0},
       {"characters/chinese-chef-02/left.png", 90, 1484, 496.5f, -41, 76, 3},
       {"characters/chinese-chef-02/right.png", 111, 1483, 494.5f, 44, 76, 3}}};
  third.stage.secondSpawn = {864.0f, 520.0f};
  third.country = u8"中国";
  third.difficultyText = u8"★★★";
  third.latitude = 35.0f;
  third.longitude = 104.0f;
  levels.push_back(third);

  return levels;
}

const OrderRecipeDef *findOrderRecipe(const LevelDef &level,
                                      const std::string &recipeId) {
  for (const auto &recipe : level.pool) {
    if (recipe.id == recipeId) {
      return &recipe;
    }
  }
  return nullptr;
}

} // namespace kitchen