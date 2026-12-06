#include "order/LevelConfig.h"

namespace kitchen {
    namespace {

        // ============================================================
        // 已确定的菜谱（目前只有日式两道）
        // 想加新国家的菜，步骤是：
        //   1. 先让 B 在 common/RecipeDefinitions.h 里加 recipeId 与配方；
        //   2. 再在这里定义一个 OrderRecipeDef；
        //   3. 最后把它加进对应关卡的 pool。
        // 在自己这边先写 id 而 B 没实现，会导致该订单永远无法交付。
        // ============================================================
        const OrderRecipeDef kSalmon{ "salmon", "三文鱼", "切配三文鱼 -> 装盘", 10 };
        const OrderRecipeDef kSalmonSushi{ "salmon_sushi", "三文鱼寿司",
                                          "切三文鱼 + 煮米饭 -> 装盘", 14 };

    }  // namespace

    std::vector<LevelDef> defaultLevels() {
        std::vector<LevelDef> levels;

        // ---- 第一关：日式，两种菜 ----
        LevelDef first;
        first.index = 0;
        first.id = "level_1";
        first.title = "第一关：日式小厨房";
        first.cuisine = "日式";
        first.timeLimit = 120.0;
        first.targetScore = 70;
        first.maxActiveOrders = 2;
        first.spawnInterval = 10.0;
        first.orderTimeLimit = 45.0;
        first.pool = { kSalmon, kSalmonSushi };
        levels.push_back(first);

        // ---- 第二关：菜系待定，暂时沿用日式两道占位 ----
        LevelDef second;
        second.index = 1;
        second.id = "level_2";
        second.title = "第二关：中国（待定）";
        second.cuisine = "待定";
        second.timeLimit = 150.0;
        second.targetScore = 110;
        second.maxActiveOrders = 3;
        second.spawnInterval = 8.0;
        second.orderTimeLimit = 40.0;
        second.pool = { kSalmon, kSalmonSushi };   // TODO: 换成新菜系的菜谱
        levels.push_back(second);

        // ---- 第三关：菜系待定，暂时沿用日式两道占位 ----
        LevelDef third;
        third.index = 2;
        third.id = "level_3";
        third.title = "第三关：其他（待定）";
        third.cuisine = "待定";
        third.timeLimit = 180.0;
        third.targetScore = 160;
        third.maxActiveOrders = 3;
        third.spawnInterval = 6.0;
        third.orderTimeLimit = 35.0;
        third.pool = { kSalmon, kSalmonSushi };    // TODO: 换成新菜系的菜谱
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