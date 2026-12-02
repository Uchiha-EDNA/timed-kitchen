#pragma once

#include "common/KitchenContracts.h"
#include <string>
#include <vector>

// B、C 共同读取这份菜谱：B 用来识别餐盘，C 用同一个 recipeId 生成和匹配订单。
// 本文件提供菜谱数据和按编号查询的函数，不包含餐盘匹配算法或订单界面。
namespace kitchen {

    // 一道菜对某一种食材的要求，例如“已切三文鱼，需要 1 份”。
    // 这里的 Request 表示配方要求，不是 A 发出的工位交互请求。
    struct IngredientRequest {
        IngredientId id;          // 要求的食材种类。
        IngredientState state;    // 要求的加工状态，原料和熟食不能混为一谈。
        int count;                // 要求份数；构造配方时需要提供一个有效的正整数。
    };

    // 一道菜的完整配方说明。
    // 本结构的字段没有另外设置默认值，新增菜谱时应像下方示例一样完整填写。
    struct RecipeDefinition {
        std::string recipeId;                       // 程序使用的唯一编号，不翻译、不随显示名称改变。
        std::string displayName;                    // 玩家看到的 UTF-8 中文菜名。
        std::vector<IngredientRequest> ingredients; // 所需食材、加工状态和数量的列表。
        bool allowExtraIngredients;                 // false 表示不允许配方以外的食材或多余份数。
    };

    // 获取日式关卡的全部菜谱，返回只读引用，因此调用者不能改动共用菜谱。
    // static 使菜谱只初始化一次；本函数不需要另写同名 .cpp 文件。
    inline const std::vector<RecipeDefinition>&getRecipeDefinition() {
        static const std::vector<RecipeDefinition> recipes = {
            {
                "salmon",                           // 交给 B、C 匹配的菜品编号。
                "三文鱼",                           // 显示名称。
                {
                    {
                        IngredientId::Salmon,         // 需要三文鱼。
                        IngredientState::Cut,         // 必须已经切配。
                        1                            // 需要 1 份。
                    }
                },
                false                               // 不允许多余食材或份数。
            },
            {
                "salmon_sushi",                     // 第二道菜的唯一编号。
                "三文鱼寿司",                       // 显示名称。
                {
                    {
                        IngredientId::Salmon,         // 第一项食材为三文鱼。
                        IngredientState::Cut,         // 需要已切配状态。
                        1
                    },
                    {
                        IngredientId::Rice,           // 第二项食材为米饭。
                        IngredientState::Cooked,      // 需要已煮熟状态，生米不满足要求。
                        1
                    }
                },
                false                               // 两项数量都应刚好满足配方要求。
            }
        };

        return recipes;
    }

    // 根据菜品编号查询配方，找不到时返回 nullptr，调用者应先判断再读取字段。
    // 注意：此函数只比较 recipeId，不会检查某个餐盘的内容是否合格。
    inline const RecipeDefinition* findRecipe(const std::string& recipeId
    ) {
        for (const RecipeDefinition& recipe : getRecipeDefinition()) {
            if (recipe.recipeId == recipeId) {
                return &recipe;                      // 返回只读配方指针，不转移所有权。
            }
        }

        return nullptr;
    }

} // 命名空间 kitchen 结束。
