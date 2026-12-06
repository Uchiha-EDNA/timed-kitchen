#pragma once

#include "common/KitchenContracts.h"
#include <string>
#include <vector>
// 目前：保存2道菜的配方

namespace kitchen {

    //一种食材的要求
    struct IngredientRequest {
        IngredientId id;          //食材种类
        IngredientState state;    //加工状态
        int count;                //要求份数
    };

    //一道菜的定义
    struct RecipeDefinition {
        std::string recipeId;                       //唯一编号
        std::string displayName;                    //显示名称
        std::vector<IngredientRequest> ingredients; //所需食材
        bool allowExtraIngredients;                 //是否允许多余食材
    };

    //获取日本关的全部菜谱
    inline const std::vector<RecipeDefinition>&getRecipeDefinition() {
        static const std::vector<RecipeDefinition> recipes = {
            {
                "salmon",
                "三文鱼",
                {
                    {
                        IngredientId::Salmon,
                        IngredientState::Cut,
                        1
                    }
                },
                false
            },
            {
                "salmon_sushi",
                "三文鱼寿司",
                {
                    {
                        IngredientId::Salmon,
                        IngredientState::Cut,
                        1
                    },
                    {
                        IngredientId::Rice,
                        IngredientState::Cooked,
                        1
                    }
                },
                false
            }
        };

  return recipes;
}

    //根据菜品编号查找配方，找不到时返回 nullptr
    inline const RecipeDefinition* findRecipe(const std::string& recipeId) {
        for (const RecipeDefinition& recipe : getRecipeDefinition()) {
            if (recipe.recipeId == recipeId) {
                return &recipe;
            }
        }

  return nullptr; // 找不着
}

} // namespace kitchen