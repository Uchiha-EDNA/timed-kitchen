#pragma once
#include "common/KitchenContracts.h"

namespace kitchen {

    class RecipeBook {
    public:
        //根据餐盘内容识别菜品
        //只读查询，不消耗食材、不清空餐盘、不计分
        DishResult inspect(const Item& item) const;

        //判断食材能否加入餐盘。
        //只做校验，真正添加由工位代码完成
        ActionResult canAddToPlate(
            const Item& plate,
            const Ingredient& ingredient
        ) const;
    };

} // namespace kitchen