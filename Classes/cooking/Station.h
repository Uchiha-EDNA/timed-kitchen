#pragma once
#include "common/KitchenContracts.h"
#include "cooking/RecipeBook.h"

#include <memory>

namespace kitchen {
    
    //整局共有六个盘子，包括库存、手持、台面和加工工位中的盘子===================================
    constexpr int kTotalPlateCount = 6;

    //加工时长参数统一放在这里，单位为秒=========================================================
    struct CookingSettings {
        double cutSeconds = 3.0;           // 切菜时间。
        double cookSeconds = 6.0;          // 煮饭时间。
        double washSeconds = 4.0;          // 洗盘时间。
        double burnDelaySeconds = 10.0;    // 做熟后到烧焦的总等待时间。
        double burnWarningSeconds = 5.0;   // 烧焦前显示红条的时间。
        double panCookSeconds = 8.0;       // 煎牛肉时间，可根据试玩调整。
        double deepFrySeconds = 10.0;      // 炸鸡时间，可根据试玩调整。
        double beverageFillSeconds = 3.0;  // 接饮料时间。
    };

    //所有工位的共同父类，只处理物品和加工规则=================================================
    class CookingStation {
    public:
        explicit CookingStation(const StationDefinition& definition) :definition_(definition) {}

        virtual ~CookingStation() = default;
        
        //只读取
        const StationDefinition& definition() const {
            return definition_;
        }

        //E要完成拾取、放置、装盘、丢弃、出餐功能
        virtual ActionResult pickOrPlace(Item& heldItem) = 0;

        //F请求开始加工，其他普通工位没有用
        virtual ActionResult startProcess(const GameFrame& frame);

        //时间统一来自C，普通工位无需更新
        virtual void update(const GameFrame&) {}

        //返回状态的副本（防止修改数据）
        StationSnapshot snapshot()const { return state_; }

        //重设置
        virtual void reset() {
            state_ = StationSnapshot{};
            playerPresent_ = false;
        }

        //人工加工工位需要由外部持续提供玩家在场信息，若离开则中断加工进度
        void setPlayerPresent(bool present) {
            playerPresent_ = present;
        }

    protected:
        StationDefinition definition_;
        StationSnapshot state_;
        bool playerPresent_ = false;
    };

    //原食材提供点，无限供应================================================================
    class IngredientSourceStation final :public CookingStation {
    public:
        IngredientSourceStation(
            const StationDefinition& definition,IngredientId ingredient
        ) : CookingStation(definition),ingredient_(ingredient){ }

        ActionResult pickOrPlace(Item& heldItem) override;


    private:
        IngredientId ingredient_;
    };

    //有限6个餐盘供应=======================================================================
    class PlateSourceStation final :public CookingStation {
    public:
        PlateSourceStation(const StationDefinition& definition,
            int& cleanPlateCount):CookingStation(definition),cleanPlateCount_(cleanPlateCount){ }

        ActionResult pickOrPlace(Item& heldItem) override;


    private:
        int& cleanPlateCount_;
    };


    //普通台面保存一个物品,台面有餐盘时，可以向其中添加食材======================================
    class CounterStation final : public CookingStation {
    public:
        CounterStation(
            const StationDefinition& definition,
            const RecipeBook& recipes
        ) : CookingStation(definition),
            recipes_(recipes) { }

        ActionResult pickOrPlace(Item& heldItem) override;

    private:
        const RecipeBook& recipes_;
    };

    //垃圾桶丢弃食材,对餐盘只清空内容，保留盘子=====================================================
    class BinStation final : public CookingStation {
    public:
        explicit BinStation(
            const StationDefinition& definition
        ) : CookingStation(definition) {
        }

        ActionResult pickOrPlace(Item& heldItem) override;
    };


    //切菜和洗盘都可以共用的加工逻辑，这是最祖先类=========================================
    class ManualStation : public CookingStation {
    public:
        ActionResult pickOrPlace(Item& heldItem) override;

        ActionResult startProcess(const GameFrame& frame) override;

        void update(const GameFrame& frame) override;

        void reset() override;

    protected:
        ManualStation(
            const StationDefinition& definition,
            double duration
        ) : CookingStation(definition),
            duration_(duration) {
        }

        virtual ActionResult validateInput(const Item& item ) const = 0;

        virtual void finishWork(Item& item) = 0;

    private:
        double duration_;
        double workedSeconds_ = 0;
        double lastTime_ = 0;

        std::uint64_t roundId_ = 0;
        std::uint64_t lastTick_ = 0;
    };

    //切菜工位操作========================================================================
    class CutStation final : public ManualStation {
    public:
        CutStation(
            const StationDefinition& definition,
            double duration = 3.0
        ) : ManualStation(definition, duration) { }

    protected:
        ActionResult validateInput(const Item& item) const override;

        void finishWork(Item& item) override;
    };

    //水槽工位操作========================================================================
    class SinkStation final : public ManualStation {
    public:
        SinkStation(
            const StationDefinition& definition,
            double duration = 4.0
        ) : ManualStation(definition, duration) {
        }

    protected:
        ActionResult validateInput(const Item& item) const override;

        void finishWork(Item& item) override;
    };

    //煮锅启动后自动加工，玩家可以离开，煮熟后进入等待取餐阶段，超时后烧焦==========================
    class PotStation final : public CookingStation {
    public:
        //初始化
        PotStation(
            const StationDefinition& definition,
            double cookSeconds = 6.0,
            double burnDelaySeconds = 8.0
        ) : CookingStation(definition),
            cookSeconds_(cookSeconds),
            burnDelaySeconds_(burnDelaySeconds) {
        }

        ActionResult pickOrPlace(Item& heldItem) override;

        ActionResult startProcess(const GameFrame& frame) override;

        void update(const GameFrame& frame) override;
        void reset() override;

    private:
        double cookSeconds_;
        double burnDelaySeconds_;

        double startedAt_ = 0;
        double lastTime_ = 0;

        std::uint64_t roundId_ = 0;
        std::uint64_t lastTick_ = 0;
    };

    //自动加工父类：启动后允许离开，统一处理进度和可选的烧焦逻辑
    class AutoCookingStation : public CookingStation {
    public:
        ActionResult pickOrPlace(Item& heldItem) override;
        ActionResult startProcess(const GameFrame& frame) override;
        void update(const GameFrame& frame) override;
        void reset() override;

    protected:
        AutoCookingStation(const StationDefinition& definition,
            double duration, double burnDelay, bool canBurn)
            : CookingStation(definition), duration_(duration),
            burnDelay_(burnDelay), canBurn_(canBurn) {
        }

        virtual ActionResult validateInput(const Item& item) const = 0;
        virtual void finishWork(Item& item) = 0;

    private:
        double duration_;
        double burnDelay_;
        bool canBurn_;
        double startedAt_ = 0.0;
        double lastTime_ = 0.0;
        std::uint64_t roundId_ = 0;
        std::uint64_t lastTick_ = 0;
    };

    //煎锅只接受生牛肉，煎熟后未及时取走会烧焦
    class FryingPanStation final : public AutoCookingStation {
    public:
        FryingPanStation(const StationDefinition& definition,
            double duration = 8.0, double burnDelay = 10.0)
            : AutoCookingStation(definition, duration, burnDelay, true) {
        }

    protected:
        ActionResult validateInput(const Item& item) const override;
        void finishWork(Item& item) override;
    };

    //炸锅只接受生鸡肉，炸熟后未及时取走会烧焦
    class DeepFryerStation final : public AutoCookingStation {
    public:
        DeepFryerStation(const StationDefinition& definition,
            double duration = 10.0, double burnDelay = 10.0)
            : AutoCookingStation(definition, duration, burnDelay, true) {
        }

    protected:
        ActionResult validateInput(const Item& item) const override;
        void finishWork(Item& item) override;
    };

    //饮料机接受空杯，完成后装满可乐，不会烧焦
    class BeverageStation final : public AutoCookingStation {
    public:
        BeverageStation(const StationDefinition& definition, double duration = 3.0)
            : AutoCookingStation(definition, duration, 0.0, false) {
        }

    protected:
        ActionResult validateInput(const Item& item) const override;
        void finishWork(Item& item) override;
    };

    //一次性空杯无限供应，不占用餐盘库存
    class CupSourceStation final : public CookingStation {
    public:
        explicit CupSourceStation(const StationDefinition& definition)
            : CookingStation(definition) {
        }

        ActionResult pickOrPlace(Item& heldItem) override;
    };

    //出餐成功后玩家空手，原餐盘转为出餐口中的脏盘=================================================
    class ServingStation final : public CookingStation {
    public:
        ServingStation(
            const StationDefinition& definition,
            const RecipeBook& recipes,
            SubmitDishHandler& submitHandler
        ) : CookingStation(definition),
            recipes_(recipes),
            submitHandler_(submitHandler) {
        }

        ActionResult pickOrPlace(Item& heldItem) override;

    private:
        const RecipeBook& recipes_;

        //持有的回调对象
        SubmitDishHandler& submitHandler_;
    };

    //按地图定义创建工位，配置无效时返回 nullptr
    //recipes、submitHandler、cleanPlateCount 必须比工位存活得更久
    std::unique_ptr<CookingStation> makeStation(
        const StationDefinition& definition,
        const RecipeBook& recipes,
        SubmitDishHandler& submitHandler,
        int& cleanPlateCount,
        const CookingSettings& settings = CookingSettings()
    );
}