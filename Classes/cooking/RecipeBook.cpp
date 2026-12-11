#include "cooking/RecipeBook.h"
#include "common/RecipeDefinitions.h"

#include <cstddef>
#include <string>
#include <vector>

namespace kitchen {
namespace {
// 读取这道菜目前的状态，只有complete乐才返回recipeId=======================
DishResult makeDishResult(DishStatus status, const std::string &message,
                          const std::string &recipeId = "") {
  DishResult result;
  result.status = status;
  result.message = message;
  if (status == DishStatus::Complete) {
    result.recipeId = recipeId;
  }
  return result;
}

// 读取行为状态==========================================================
ActionResult makeActionResult(bool success, Failure failure,
                              const std::string &message) {
  ActionResult result;
  result.success = success;
  result.failure = failure;
  result.message = message;
  return result;
}

// 返回不能装盘的原因；若返回空指针表示通过基础检查===============================
const char *ingredientError(const Ingredient &food) {
  if (food.id == IngredientId::None) {
    return u8"存在无效食材";
  }
  if (food.state == IngredientState::Burnt) {
    return u8"烧焦食材不能装盘或出餐";
  }
  if ((food.id == IngredientId::Beef || food.id == IngredientId::Chicken) &&
      food.state != IngredientState::Cooked) {
    return u8"牛肉和鸡肉必须先加工至熟透";
  }
  if ((food.id == IngredientId::WokBeef || food.id == IngredientId::Egg) &&
      food.state != IngredientState::Cooked) {
    return u8"中式牛肉和鸡蛋炒熟后才能装盘";
  }
  return nullptr;
}

// 仅匹配餐盘配方，杯装饮料另识别=============================================
DishStatus matchPlateRecipe(const std::vector<Ingredient> &contents,
                            const RecipeDefinition &recipe) {

  if (recipe.container != ItemKind::Plate || recipe.drink != DrinkId::None ||
      recipe.recipeId.empty() || recipe.ingredients.empty()) {
    return DishStatus::Invalid;
  }

  std::vector<int> lack;
  for (const IngredientRequest &requirement : recipe.ingredients) {
    if (requirement.count <= 0 || requirement.id == IngredientId::None ||
        requirement.state == IngredientState::Burnt) {
      return DishStatus::Invalid;
    }
    lack.push_back(requirement.count);
  }

  // 每份食材只能抵扣一个需求，检查多放和错误组合
  for (const Ingredient &food : contents) {
    bool matched = false;
    for (std::size_t i = 0; i < recipe.ingredients.size(); ++i) {
      const IngredientRequest &requirement = recipe.ingredients[i];
      if (lack[i] > 0 && food.id == requirement.id &&
          food.state == requirement.state) {
        --lack[i];
        matched = true;
        break;
      }
    }
    if (!matched && !recipe.allowExtraIngredients) {
      return DishStatus::Invalid;
    }
  }

  for (int count : lack) {
    if (count > 0) {
      return DishStatus::Incomplete;
    }
  }
  return DishStatus::Complete;
}

// 仅对已经通过配方校验的来调用
std::size_t requiredCount(const RecipeDefinition &recipe) {
  std::size_t count = 0;

  for (const IngredientRequest &requirement : recipe.ingredients) {
    count += static_cast<std::size_t>(requirement.count);
  }

  return count;
}
} // namespace

// 包含了餐盘和杯子的状态返回==============================================================
DishResult RecipeBook::inspect(const Item &item) const {
  if (item.kind == ItemKind::Plate) {
    return inspectPlate(item);
  }
  if (item.kind == ItemKind::Cup) {
    return inspectCup(item);
  }
  return makeDishResult(DishStatus::Invalid,
                        u8"请使用餐盘或装好饮料的杯子出餐");
}

// 判断盘子状态============================================================================
DishResult RecipeBook::inspectPlate(const Item &plate) const {
  // 判断是否是脏盘子
  if (plate.dirtyPlate) {
    return makeDishResult(DishStatus::Invalid, u8"这是脏碟子，需要清洗");
  }

  // 判断是否是空盘子
  if (plate.contents.empty()) {
    return makeDishResult(DishStatus::EmptyPlate, u8"这是空盘");
  }

  // 判断食物中的食材是否符合条件，若不符合则返回原因
  for (const Ingredient &food : plate.contents) {
    const char *error = ingredientError(food);
    if (error != nullptr) {
      return makeDishResult(DishStatus::Invalid, error);
    }
  }

  const RecipeDefinition *bestRecipe = nullptr;
  std::size_t bestCount = 0;
  bool incomplete = false;

  // 多道菜同时匹配时，优先需求更多的菜，同数量时优先不允许额外食材的配方
  for (const RecipeDefinition &recipe : getRecipeDefinition()) {
    if (recipe.container != ItemKind::Plate) {
      continue;
    }

    const DishStatus status = matchPlateRecipe(plate.contents, recipe);

    if (status == DishStatus::Complete) {
      const std::size_t count = requiredCount(recipe);
      if (!bestRecipe || count > bestCount ||
          (count == bestCount && bestRecipe->allowExtraIngredients &&
           !recipe.allowExtraIngredients)) {
        bestRecipe = &recipe;
        bestCount = count;
      }
    } else if (status == DishStatus::Incomplete) {
      incomplete = true;
    }
  }

  if (bestRecipe) {
    return makeDishResult(DishStatus::Complete,
                          std::string(u8"已完成：") + bestRecipe->displayName,
                          bestRecipe->recipeId);
  }

  if (incomplete) {
    return makeDishResult(DishStatus::Incomplete, u8"菜品尚未完成，还缺少食材");
  }

  return makeDishResult(DishStatus::Invalid,
                        u8"食材种类、加工状态或数量不符合菜谱");
}

// 判断杯子状态======================================================================
DishResult RecipeBook::inspectCup(const Item &cup) const {
  if (cup.drink == DrinkId::None) {
    return makeDishResult(DishStatus::Incomplete, u8"这是空杯，请先接满饮料");
  }

  for (const RecipeDefinition &recipe : getRecipeDefinition()) {
    // 饮料配方需要杯子、有效饮料类型，且没有固体食材
    if (recipe.container != ItemKind::Cup || recipe.recipeId.empty() ||
        !recipe.ingredients.empty() || recipe.drink == DrinkId::None) {
      continue;
    }
    if (cup.drink == recipe.drink) {
      return makeDishResult(DishStatus::Complete,
                            std::string(u8"已完成：") + recipe.displayName,
                            recipe.recipeId);
    }
  }
  return makeDishResult(DishStatus::Invalid, u8"杯内饮料不符合任何已登记配方");
}

// 检查是否为餐盘、是否已满、食材是否允许装盘；只校验，不修改数据===============================
ActionResult RecipeBook::canAddToPlate(const Item &plate,
                                       const Ingredient &ingredient) const {
  // 判断是否为盘子
  if (plate.kind != ItemKind::Plate) {
    return makeActionResult(false, Failure::WrongItem, u8"目标物品不是餐盘");
  }

  // 判断是否是脏盘子
  if (plate.dirtyPlate) {
    return makeActionResult(false, Failure::WrongItem, u8"脏盘需要清洗");
  }
  //============为了便于玩耍，第三关允许将生牛肉装入盘子

  // 错误食材返回原因
  const char *error = ingredientError(ingredient);
  if (error != nullptr) {
    return makeActionResult(false, Failure::WrongItem, error);
  }

  // 在副本中添加，保证本函数不会修改原餐盘（const）
  Item candidate = plate;
  candidate.contents.push_back(ingredient);

  const DishResult dish = inspect(candidate);

  // 添加之后，必须仍是一道完整菜或某道菜的合法未完成组合。
  if (dish.status != DishStatus::Complete &&
      dish.status != DishStatus::Incomplete) {
    return makeActionResult(false, Failure::InvalidDish, dish.message);
  }

  return makeActionResult(true, Failure::None, u8"可以加入餐盘");
}
} // namespace kitchen