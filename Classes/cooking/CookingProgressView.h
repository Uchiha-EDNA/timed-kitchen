#pragma once
#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "world/KitchenLayout.h"

#include <functional>
#include <string>
#include <unordered_map>

namespace kitchen {

    //绘制工位进度条和完成、烧焦图标
    class CookingProgressView final : public cocos2d::Node {
    public:
        //根据工位编号查询该工位的当前状态
        using SnapshotProvider =
            std::function<StationSnapshot(const std::string&)>;

        //根据地图中的加工工位创建显示节点
        static CookingProgressView* create(const KitchenLayout& layout);

        //每帧调用，刷新所有加工工位
        void refresh(
            const SnapshotProvider& provider,
            double burnWarningSeconds
        );

    private:
        struct Entry {
            cocos2d::DrawNode* drawing = nullptr;
            bool canBurn = false; //煮锅、煎锅、炸锅、炒锅为真；其他加工工位不会烧焦
        };

        bool initWithLayout(const KitchenLayout& layout);

        //绘制一条从左向右增长的进度条，比例范围为零到一
        void drawBar(
            cocos2d::DrawNode* drawing,
            float progress,
            const cocos2d::Color4F& color
        );

        //绘制完成勾
        void drawCheck(cocos2d::DrawNode* drawing);

        //绘制烧焦叉
        void drawCross(cocos2d::DrawNode* drawing);

        std::unordered_map<std::string, Entry> entries_;
    };

}