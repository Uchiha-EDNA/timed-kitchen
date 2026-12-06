#include "order/LevelConfig.h"

namespace kitchen {

    std::vector<LevelDef> defaultLevels() {
        // id 只能取 "salmon" 或 "salmon_sushi"，
        // 因为 B 的 RecipeBook 只认这两个（见 common/RecipeDefinitions.h）。
        const OrderRecipeDef salmon{ "salmon", "三文鱼", "切配三文鱼 -> 装盘", 10 };
        const OrderRecipeDef sushi{ "salmon_sushi", "三文鱼寿司", "切三文鱼 + 煮米饭 -> 装盘", 14 };

        std::vector<LevelDef> levels;

        LevelDef first;
        first.index = 0;
        first.id = "level_1";
        first.title = "第一关：小厨房热身";
        first.timeLimit = 120.0;
        first.targetScore = 60;
        first.maxActiveOrders = 2;
        first.spawnInterval = 10.0;
        first.orderTimeLimit = 45.0;
        first.pool = { salmon };
        levels.push_back(first);

        LevelDef second;
        second.index = 1;
        second.id = "level_2";
        second.title = "第二关：双菜并进";
        second.timeLimit = 150.0;
        second.targetScore = 110;
        second.maxActiveOrders = 3;
        second.spawnInterval = 8.0;
        second.orderTimeLimit = 40.0;
        second.pool = { salmon, sushi };
        levels.push_back(second);

        LevelDef third;
        third.index = 2;
        third.id = "level_3";
        third.title = "第三关：高峰时刻";
        third.timeLimit = 180.0;
        third.targetScore = 160;
        third.maxActiveOrders = 3;
        third.spawnInterval = 6.0;
        third.orderTimeLimit = 35.0;
        third.pool = { salmon, sushi };
        levels.push_back(third);

        return levels;
    }

    const OrderRecipeDef* findOrderRecipe(const LevelDef& level, const std::string& recipeId) {
        for (const auto& recipe : level.pool) {
            if (recipe.id == recipeId) {
                return &recipe;
            }
        }
        return nullptr;
    }

}  // namespace kitchen