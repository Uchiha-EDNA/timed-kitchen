#pragma once
#include "common/KitchenContracts.h"
#include "cooking/RecipeBook.h"
#include "cooking/Station.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace kitchen {

	class KitchenSystem final : public IKitchenSystem {
	public:
		explicit KitchenSystem(
			const CookingSettings& settings = CookingSettings());

		~KitchenSystem() override = default;

		//工位持有本对象成员的引用，因此禁止复制或移动整个系统。
		KitchenSystem(const KitchenSystem&) = delete;//禁止复制构造
		KitchenSystem& operator=(const KitchenSystem&) = delete;//禁止复制赋值
		KitchenSystem(KitchenSystem&&) = delete;//禁止移动构造
		KitchenSystem& operator=(KitchenSystem&&) = delete;//禁止移动赋值

		//A:执行一次 E 或 F 操作
		ActionResult interact(
			const InteractionRequest& request,
			Item& heldItem
		) override;

        //C:使用统一游戏时间更新全部工位
        void update(const GameFrame& frame) override;

        //A:获取指定工位的只读状态
        StationSnapshot snapshot(
            const std::string& stationId
        ) const override;

        //使用已有菜谱系统识别餐盘
        DishResult inspectDish(
            const Item& plate
        ) const override;

        //初始化或重开时调用，重建全部工位并恢复盘子库存
        void reset(
            const std::vector<StationDefinition>& definitions,
            const GameFrame& frame
        ) override;

        //C:注册订单提交函数
        void setSubmitDishHandler(
            SubmitDishHandler handler
        ) override;

        //A:持续提供玩家当前可进行人工加工的工位编号,离开加工范围时传入空字符串
        void setPlayerStation(const std::string& stationId);

        //这里只返回库存中的干净盘数量
        int cleanPlateCount() const {
            return cleanPlateCount_;
        }

        const CookingSettings& settings() const {
            return settings_;
        }

    private:
        using StationMap = std::unordered_map<
            std::string,
            std::unique_ptr<CookingStation>
        >;

        //这些成员必须比引用它们的工位存活得更久。
        CookingSettings settings_;
        RecipeBook recipes_;
        SubmitDishHandler submitHandler_;
        int cleanPlateCount_ = kTotalPlateCount;

        //按唯一编号保存工位
        StationMap stations_;

        //保存最后一次接受的游戏时间快照
        GameFrame currentFrame_;

        bool initialized_ = false;

        //防止订单回调重新进入交互函数。
        bool interacting_ = false;
    
	};
}