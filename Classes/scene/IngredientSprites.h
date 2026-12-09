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
       "ingredients/chicken-burnt.png"}, // 【哪种食材、处于什么状态、用哪张图片】
  };
  for (const auto &entry : textures) {
    if (entry.id == ingredient.id && entry.state == ingredient.state)
      return entry.path;
  }
  return nullptr;
}

// 沿用 Sprite::create 的相对资源路径和贴图缓存，统一缩放以保留长宽比。
inline cocos2d::Sprite *createFitted(const Ingredient &ingredient,
                                     const cocos2d::Size &limit) {
  const char *path = texturePath(ingredient);
  if (!path)
    return nullptr;

  auto *sprite = cocos2d::Sprite::create(path);
  if (!sprite)
    return nullptr;

  const auto size = sprite->getContentSize();
  // 防止加入熟、焦鸡肉/牛肉图时，图片缩小
  // const bool heated = ingredient.state == IngredientState::Cooked ||
  //                     ingredient.state == IngredientState::Burnt;
  // if (heated && ingredient.id == IngredientId::Beef) {
  //   const cocos2d::Rect pixels(170.0f, 270.0f, 906.0f, 768.0f);
  //   sprite->setTextureRect(CC_RECT_PIXELS_TO_POINTS(pixels));
  // } else if (heated && ingredient.id == IngredientId::Chicken) {
  //   const cocos2d::Rect pixels(130.0f, 278.0f, 1000.0f, 754.0f);
  //   sprite->setTextureRect(CC_RECT_PIXELS_TO_POINTS(pixels));
  // }
  const float scaleX = limit.width / size.width;
  const float scaleY = limit.height / size.height;
  sprite->setScale(scaleX < scaleY ? scaleX : scaleY);
  return sprite;
}

} // namespace ingredientSprites
} // namespace kitchen
