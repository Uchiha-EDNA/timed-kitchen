#ifndef KITCHEN_BRIDGE_H
#define KITCHEN_BRIDGE_H
#include "KitchenContracts.h"
#include "world/KitchenLayout.h"
// ！！尚未用于初始化B的系统
namespace kitchen {
// 输入：A 已解析好的厨房地图；输出：交给B的工位定义列表和失败原因
inline bool makeStationDefinitions(const KitchenLayout &layout,
                                   std::vector<StationDefinition> &output,
                                   std::string &error) {
  std::vector<StationDefinition> definitions; // 创建临时工位定义列表
  error.clear();
  for (const auto &station : layout.stations) { // 遍历地图里的所有工位
    StationDefinition definition;
    definition.id = station.id; // 复制每个工位的 id
    const std::string &kind = station.kind;
    // 把字符串 kind 转成 StationKind 枚举
    if (kind == "emptyArea")
      definition.kind = StationKind::emptyArea;
    else if (kind == "bin")
      definition.kind = StationKind::bin;
    else if (kind == "servingArea")
      definition.kind = StationKind::servingArea;
    // 对三文鱼和米饭取材区填写对应食材种类
    else if (kind == "salmonArea") {
      definition.kind = StationKind::salmonArea;
      definition.sourceIngredient = IngredientId::Salmon;
    } else if (kind == "riceArea") {
      definition.kind = StationKind::riceArea;
      definition.sourceIngredient = IngredientId::Rice;
    }

    else if (kind == "sinkArea")
      definition.kind = StationKind::sinkArea;
    else if (kind == "cutArea")
      definition.kind = StationKind::cutArea;
    else if (kind == "plate")
      definition.kind = StationKind::plate;
    else if (kind == "potArea")
      definition.kind = StationKind::potArea;
    else {
      error = "Unknown station kind: " + kind;
      return false;
    }
    // 如果地图还填写了 sourceIngredient，检查它是否与工位类型一致
    if (!station.sourceIngredient.empty()) {
      const bool matches = (definition.kind == StationKind::salmonArea &&
                            station.sourceIngredient == "salmon") ||
                           (definition.kind == StationKind::riceArea &&
                            station.sourceIngredient == "rice");
      if (!matches) {
        error = "Source ingredient conflicts with station kind: " + station.id;
        return false;
      }
    }
    definitions.push_back(definition);
  }
  output = definitions; // 全部成功后，将临时列表赋给 output
  return true;
  /*eg.
  地图字符串 kind = "salmonArea"
              ↓
  接口枚举 StationKind::salmonArea
  食材枚举 IngredientId::Salmon
  */
}
} // namespace kitchen
#endif
