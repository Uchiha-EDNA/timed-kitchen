#ifndef KITCHEN_BRIDGE_H
#define KITCHEN_BRIDGE_H
#include "KitchenContracts.h"
#include "world/KitchenLayout.h"

namespace kitchen {
// A calls this once per map. B gets ids/types; it does not read screen positions.
inline bool makeStationDefinitions(const KitchenLayout& layout,
                                  std::vector<StationDefinition>& output,
                                  std::string& error) {
    std::vector<StationDefinition> definitions;
    error.clear();
    for (const auto& station : layout.stations) {
        StationDefinition definition;
        definition.id = station.id;
        const std::string& kind = station.kind;
        if (kind == "emptyArea") definition.kind = StationKind::emptyArea;
        else if (kind == "bin") definition.kind = StationKind::bin;
        else if (kind == "servingArea") definition.kind = StationKind::servingArea;
        else if (kind == "salmonArea") {
            definition.kind = StationKind::salmonArea;
            definition.sourceIngredient = IngredientId::Salmon;
        } else if (kind == "riceArea") {
            definition.kind = StationKind::riceArea;
            definition.sourceIngredient = IngredientId::Rice;
        }
        else if (kind == "sinkArea") definition.kind = StationKind::sinkArea;
        else if (kind == "cutArea") definition.kind = StationKind::cutArea;
        else if (kind == "plate") definition.kind = StationKind::plate;
        else if (kind == "potArea") definition.kind = StationKind::potArea;
        else { error = "Unknown station kind: " + kind; return false; }
        if (!station.sourceIngredient.empty()) {
            const bool matches =
                (definition.kind == StationKind::salmonArea && station.sourceIngredient == "salmon") ||
                (definition.kind == StationKind::riceArea && station.sourceIngredient == "rice");
            if (!matches) {
                error = "Source ingredient conflicts with station kind: " + station.id;
                return false;
            }
        }
        definitions.push_back(definition);
    }
    output = definitions;
    return true;
}
} // namespace kitchen
#endif
