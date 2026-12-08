#pragma once
#include "common/KitchenContracts.h"

namespace kitchen {

    class RecipeBook {
    public:
        //识别餐盘菜品或杯装饮料
        DishResult inspect(const Item& item) const;

        //判断食材加入餐盘后是否仍符合某道配方
        //只做校验，实际添加由工位完成
        ActionResult canAddToPlate(
            const Item& plate,
            const Ingredient& ingredient) const;

    private:
        //检查餐盘清洁状态，并匹配食材种类、加工状态和数量
        DishResult inspectPlate(const Item& plate) const;

        //检查杯内饮料，空杯返回未完成
        DishResult inspectCup(const Item& cup) const;
    };
} // namespace kitchen