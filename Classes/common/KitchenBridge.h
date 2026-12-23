#ifndef KITCHEN_BRIDGE_H
#define KITCHEN_BRIDGE_H

#include "KitchenContracts.h"
#include "world/KitchenLayout.h"
#include <utility>

namespace kitchen {

// 将各地图共用的工位名称转换为加工系统使用的类型。
inline bool makeStationDefinitions(const KitchenLayout &layout,
                                   std::vector<StationDefinition> &output,
                                   std::string &error) {
  struct StationType {
    const char *key;
    StationKind kind;
    IngredientId ingredient;
    const char *ingredientName;
  };
  // 绑定取料口和可以取出的东西
  static constexpr StationType types[] = {
      {"emptyArea", StationKind::emptyArea, IngredientId::None, ""},
      {"bin", StationKind::bin, IngredientId::None, ""},
      {"servingArea", StationKind::servingArea, IngredientId::None, ""},
      {"salmonArea", StationKind::salmonArea, IngredientId::Salmon, "salmon"},
      {"riceArea", StationKind::riceArea, IngredientId::Rice, "rice"},
      {"sinkArea", StationKind::sinkArea, IngredientId::None, ""},
      {"cutArea", StationKind::cutArea, IngredientId::None, ""},
      {"plate", StationKind::plate, IngredientId::None, ""},
      {"potArea", StationKind::potArea, IngredientId::None, ""},
      {"beefArea", StationKind::beefArea, IngredientId::Beef, "beef"},
      {"chickenArea", StationKind::chickenArea, IngredientId::Chicken,
       "chicken"},
      {"breadArea", StationKind::breadArea, IngredientId::Bread, "bread"},
      {"fryingPan", StationKind::fryingPan, IngredientId::None, ""},
      {"deepFryer", StationKind::deepFryer, IngredientId::None, ""},
      {"cup", StationKind::cup, IngredientId::None, ""},
      {"beverageArea", StationKind::beverageArea, IngredientId::None, ""},
      {"wokBeefArea", StationKind::wokBeefArea, IngredientId::WokBeef,
       "wok_beef"},
      {"eggArea", StationKind::eggArea, IngredientId::Egg, "egg"},
      {"beefCutArea", StationKind::beefCutArea, IngredientId::None, ""},
      {"wokArea", StationKind::wokArea, IngredientId::None, ""},
      {"herbalTeaArea", StationKind::herbalTeaArea, IngredientId::None, ""},
      {"porcelainCup", StationKind::porcelainCup, IngredientId::None, ""},
  };

  std::vector<StationDefinition> definitions;
  definitions.reserve(layout.stations.size());
  error.clear();
  for (const auto &station : layout.stations) {
    const StationType *type = nullptr;
    for (const auto &candidate : types) {
      if (station.kind == candidate.key) {
        type = &candidate;
        break;
      }
    }
    if (!type) {
      error = "未登记的工位类型：" + station.kind;
      return false;
    }
    if (!station.sourceIngredient.empty() &&
        station.sourceIngredient != type->ingredientName) {
      error = "取料类型与工位不匹配：" + station.id;
      return false;
    }
    // 初始盘数属于地图配置，传给后台用于开局和重开。
    if (station.initialPlateCount < 0 ||
        (station.initialPlateCount > 0 &&
            type->kind != StationKind::emptyArea)) {
        error = "初始盘堆必须配置在普通台面上：" + station.id;
        return false;
    }
    StationDefinition definition;
    definition.id = station.id;
    definition.kind = type->kind;
    definition.sourceIngredient = type->ingredient;
    definition.initialPlateCount = station.initialPlateCount;
    definitions.push_back(std::move(definition));
  }
  output = std::move(definitions);
  return true;
}

} // namespace kitchen
#endif
