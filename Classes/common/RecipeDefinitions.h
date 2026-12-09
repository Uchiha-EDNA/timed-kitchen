#pragma once

#include "common/KitchenContracts.h"
#include <string>
#include <vector>

namespace kitchen {

    //一道菜对某一种食材的要求
    struct IngredientRequest {
        IngredientId id;        //要求的食材种类
        IngredientState state;  //要求的加工状态
        int count;              //要求份数，必须为正整数
    };

    //一道菜或饮料的完整配方
    struct RecipeDefinition {
        std::string recipeId;       //程序使用的唯一编号
        std::string displayName;    //玩家看到的 UTF-8 中文名称

        //餐盘配方需要的食材、状态和数量
        //注：杯装饮料没有固体食材，此列表为空
        std::vector<IngredientRequest> ingredients;

        //是否允许配方以外的食材或多余份数
        bool allowExtraIngredients;

        //要求的容器，只使用Plate或Cup
        ItemKind container;

        //杯装饮料要求的饮料类型
        //餐盘配方填写 None
        DrinkId drink;
    };

    //获取全部菜谱
    //每个关卡出现哪些订单，由关卡配置决定
    inline const std::vector<RecipeDefinition>& getRecipeDefinition() {
        static const std::vector<RecipeDefinition> recipes = {
            //日式：已切三文鱼一份，使用餐盘
            {
                "salmon",
                u8"三文鱼",
                {
                    {IngredientId::Salmon, IngredientState::Cut, 1}
                },
                false,
                ItemKind::Plate,
                DrinkId::None
            },

            //日式：已切三文鱼和熟米饭各一份，使用餐盘
            {
                "salmon_sushi",
                u8"三文鱼寿司",
                {
                    {IngredientId::Salmon, IngredientState::Cut, 1},
                    {IngredientId::Rice, IngredientState::Cooked, 1}
                },
                false,
                ItemKind::Plate,
                DrinkId::None
            },

            //美式：炸熟的鸡肉一份，使用餐盘
            {
                "fried_chicken",
                u8"炸鸡",
                {
                    {IngredientId::Chicken, IngredientState::Cooked, 1}
                },
                false,
                ItemKind::Plate,
                DrinkId::None
            },

            //美式：煎熟牛肉和面包各一份，使用餐盘
            //面包直接使用，不加工
            {
                "burger",
                u8"汉堡",
                {
                    {IngredientId::Beef, IngredientState::Cooked, 1},
                    {IngredientId::Bread, IngredientState::Raw, 1}
                },
                false,
                ItemKind::Plate,
                DrinkId::None
            },

            //美式：装满可乐的杯子，不需要固体食材
            {
                "cola",
                u8"可乐",
                {},
                false,
                ItemKind::Cup,
                DrinkId::Cola
            }
        };

        return recipes;
    }

    //根据菜品编号查找配方
    //找不到时返回 nullptr，调用者应先检查返回值
    inline const RecipeDefinition* findRecipe(
        const std::string& recipeId) {
        for (const RecipeDefinition& recipe : getRecipeDefinition()) {
            if (recipe.recipeId == recipeId) {
                return &recipe;
            }
        }

        return nullptr;
    }

} //命名空间 kitchen 结束。