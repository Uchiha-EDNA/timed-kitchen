#ifndef KITCHEN_ORDER_LEVEL_CONFIG_H
#define KITCHEN_ORDER_LEVEL_CONFIG_H

#include <string>
#include <vector>

namespace kitchen {

    // 订单里的一道菜。
    // id 必须与 common/RecipeDefinitions.h 里的 recipeId 完全一致，
    // 否则 B 的 inspectDish 永远对不上，订单永远匹配不到。
    struct OrderRecipeDef {
        std::string id;        // "salmon" / "salmon_sushi"
        std::string name;      // 界面显示
        std::string steps;     // 加工提示
        int baseScore = 10;    // 基础分
    };

    // 一关的数值与菜谱配置。
    struct LevelDef {
        int index = 0;
        std::string id;                 // "level_1"
        std::string title;              // 关卡选择页显示
        std::string cuisine;            // 菜系主题，例如“日式”；纯展示用

        double timeLimit = 180.0;       // 关卡总时长（秒）
        int targetScore = 80;           // 达标分
        int maxActiveOrders = 2;        // 同时最多几张订单
        double spawnInterval = 8.0;     // 每隔多少秒尝试出一单
        double orderTimeLimit = 45.0;   // 单张订单倒计时（秒）

        std::vector<OrderRecipeDef> pool;  // 本关可能出现的菜
    };

    // 三关配置。
    std::vector<LevelDef> defaultLevels();

    // 按 id 查本关菜谱，找不到返回 nullptr。
    const OrderRecipeDef* findOrderRecipe(const LevelDef& level, const std::string& recipeId);

}  // namespace kitchen

#endif