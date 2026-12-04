#pragma once

#include "common/KitchenContracts.h"
#include <string>
#include <vector>
// 目前：保存2道菜的配方

// B、C 共同读取这份菜谱：B 用来识别餐盘，C 用同一个 recipeId 生成和匹配订单。
// 本文件提供菜谱数据和按编号查询的函数，不包含餐盘匹配算法或订单界面。
namespace kitchen {

// 配方需要的一种食材
struct IngredientRequest {
  IngredientId id;       // 要求的食材种类。
  IngredientState state; // 必须处于什么加工状态
  int count;             // 要求份数
};

// 一道菜的完整配方说明
// 本结构的字段没有另外设置默认值，新增菜谱时应像下方示例一样完整填写。
struct RecipeDefinition {
  std::string recipeId;    // 程序使用的唯一编号
  std::string displayName; // 玩家看到的中文菜名。
  std::vector<IngredientRequest>
      ingredients;            // 配方要求列表：所需食材、加工状态和数量的列表。
  bool allowExtraIngredients; // 是否允许额外食材
};

// 获取日式关卡的全部菜谱，返回只读引用，因此调用者不能改动共用菜谱。
// 返回全部菜谱的只读引用
inline const std::vector<RecipeDefinition> &getRecipeDefinition() {
  static const std::vector<RecipeDefinition> recipes = {
      // static const：菜谱数据只初始化一次；后续调用使用同一份数据；
      // 调用方不能通过返回的只读引用修改菜谱
      {
          "salmon", // 交给 B、C 匹配的菜品编号。
          "三文鱼", // 显示名称。
          {{
              IngredientId::Salmon, // 需要三文鱼。
              IngredientState::Cut, // 必须已经切配。
              1                     // 需要 1 份。
          }},
          false // 不允许多余食材或份数。
      },
      {
          "salmon_sushi",         // 第二道菜的唯一编号。
          "三文鱼寿司",           // 显示名称。
          {{IngredientId::Salmon, // 第一项食材为三文鱼。
            IngredientState::Cut, // 需要已切配状态。
            1},
           {IngredientId::Rice,      // 第二项食材为米饭。
            IngredientState::Cooked, // 需要已煮熟状态，生米不满足要求。
            1}},
          false // 两项数量都应刚好满足配方要求。
      }
      // 加餐入口
      //{}
  };

  return recipes;
}

// ！！注意：此函数只比较 recipeId，不会检查某个餐盘的内容是否合格。
// 根据菜品编号查询配方
inline const RecipeDefinition *findRecipe(const std::string &recipeId) {
  for (const RecipeDefinition &recipe :
       getRecipeDefinition()) { // 遍历getRecipeDefinition() 返回的列表
    if (recipe.recipeId == recipeId) {
      return &recipe; // 找到编号相同的菜，返回它的地址
    }
  }

  return nullptr; // 找不着
}

} // namespace kitchen
