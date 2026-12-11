#pragma once

#include "cocos2d.h"
#include "common/KitchenContracts.h"

namespace kitchen {
namespace ingredientSprites {

// 所有关卡共用此表。食材类型和加工状态必须同时匹配。
inline const char *texturePath(const Ingredient &ingredient) {
  struct Mapping {
    IngredientId id;
    IngredientState state;
    const char *path;
  };
  static constexpr Mapping textures[] = {
      {IngredientId::Rice, IngredientState::Raw, "ingredients/rice-raw.png"},
      {IngredientId::Rice, IngredientState::Cooked,
       "ingredients/rice-cooked.png"},
      {IngredientId::Rice, IngredientState::Burnt,
       "ingredients/rice-burnt.png"},
      {IngredientId::Salmon, IngredientState::Raw,
       "ingredients/salmon-raw.png"},
      {IngredientId::Salmon, IngredientState::Cut,
       "ingredients/salmon-cut.png"},
      {IngredientId::Beef, IngredientState::Raw, "ingredients/beef-raw.png"},
      {IngredientId::Chicken, IngredientState::Raw,
       "ingredients/chicken-raw.png"},
      {IngredientId::Bread, IngredientState::Raw, "ingredients/bread.png"},
      {IngredientId::Beef, IngredientState::Cooked,
       "ingredients/beef-cooked.png"},
      {IngredientId::Beef, IngredientState::Burnt,
       "ingredients/beef-burnt.png"},
      {IngredientId::Chicken, IngredientState::Cooked,
       "ingredients/chicken-cooked.png"},
      {IngredientId::Chicken, IngredientState::Burnt,
       "ingredients/chicken-burnt.png"},
      {IngredientId::WokBeef, IngredientState::Raw,
       "ingredients/wok-beef-raw.png"},
      {IngredientId::WokBeef, IngredientState::Cut,
       "ingredients/wok-beef-cut.png"},
      {IngredientId::WokBeef, IngredientState::Cooked,
       "ingredients/wok-beef-cooked.png"},
      {IngredientId::WokBeef, IngredientState::Burnt,
       "ingredients/wok-beef-burnt.png"},
      {IngredientId::Egg, IngredientState::Raw, "ingredients/egg-raw.png"},
      {IngredientId::Egg, IngredientState::Cooked,
       "ingredients/egg-cooked.png"},
      {IngredientId::Egg, IngredientState::Burnt, "ingredients/egg-burnt.png"},
      // 【哪种食材、处于什么状态、用哪张图片】
  };
  for (const auto &entry : textures) {
    if (entry.id == ingredient.id && entry.state == ingredient.state)
      return entry.path;
  }
  return nullptr;
}

// 沿用 Sprite::create 的相对资源路径和贴图缓存，统一缩放以保留长宽比。
inline cocos2d::Sprite *createFitted(const char *path,
                                     const cocos2d::Size &limit) {
  if (!path)
    return nullptr;

  auto *sprite = cocos2d::Sprite::create(path);
  if (!sprite)
    return nullptr;

  const auto size = sprite->getContentSize();
  const float scaleX = limit.width / size.width;
  const float scaleY = limit.height / size.height;
  sprite->setScale(scaleX < scaleY ? scaleX : scaleY);
  return sprite;
}
inline cocos2d::Sprite *createFitted(const Ingredient &ingredient,
                                     const cocos2d::Size &limit) {
  return createFitted(texturePath(ingredient), limit);
}

inline const char *cupTexturePath(const Item &cup) {
  if (cup.drink == DrinkId::HerbalTea)
    return "ingredients/herbal-tea.png";

  if (cup.drink == DrinkId::Cola)
    return "ingredients/cola-glass.png";

  return cup.cupStyle == CupStyle::Porcelain ? "ingredients/porcelain-cup.png"
                                             : "ingredients/empty-glass.png";
}
// 读取Ttem::drink，让手上、桌上和饮料机里的杯子共用同一尺寸
inline cocos2d::Sprite *createCup(const Item &cup) {
  return createFitted(cupTexturePath(cup), cocos2d::Size(36.0f, 54.0f));
}
} // namespace ingredientSprites
} // namespace kitchen
