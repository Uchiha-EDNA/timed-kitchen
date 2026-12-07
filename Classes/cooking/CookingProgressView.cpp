#include "cooking/CookingProgressView.h"

#include <cmath>
#include <new>

namespace kitchen {

    namespace {

        //防止绘图比例超出有效范围
        float clampProgress(float value) {
            if (!std::isfinite(value)) {
                return 0.0f;
            }

            if (value < 0.0f) {
                return 0.0f;
            }

            if (value > 1.0f) {
                return 1.0f;
            }

            return value;
        }

    }

    CookingProgressView* CookingProgressView::create(
        const KitchenLayout& layout
    ) {
        auto* view = new (std::nothrow) CookingProgressView();

        if (view != nullptr && view->initWithLayout(layout)) {
            view->autorelease();
            return view;
        }

        delete view;
        return nullptr;
    }

    bool CookingProgressView::initWithLayout(
        const KitchenLayout& layout
    ) {
        if (!cocos2d::Node::init()) {
            return false;
        }

        for (const auto& station : layout.stations) {
            const bool supported =
                station.kind == "cutArea" ||
                station.kind == "potArea" ||
                station.kind == "sinkArea";

            if (!supported) {
                continue;
            }

            Entry entry;
            entry.canBurn = station.kind == "potArea";
            entry.drawing = cocos2d::DrawNode::create();

            if (entry.drawing == nullptr) {
                return false;
            }

            //解析后的bounds已经是游戏坐标，不要再次翻转纵坐标
            //将进度条放在工位上方，随后可根据实际画面调整偏移量
            entry.drawing->setPosition(
                cocos2d::Vec2(
                    station.bounds.x + station.bounds.width * 0.5f,
                    station.bounds.y + station.bounds.height + 26.0f
                )
            );

            addChild(entry.drawing);
            entries_.emplace(station.id, entry);
        }

        return true;
    }

    void CookingProgressView::refresh(
        const SnapshotProvider& provider,
        double burnWarningSeconds
    ) {
        const cocos2d::Color4F green(0.20f, 0.90f, 0.30f, 1.0f);
        const cocos2d::Color4F red(1.0f, 0.20f, 0.15f, 1.0f);

        for (auto& pair : entries_) {
            Entry& entry = pair.second;
            auto* drawing = entry.drawing;

            //每次重新根据后台状态绘制，避免上一份食物的图标残留
            drawing->clear();

            if (!provider) {
                continue;
            }

            const StationSnapshot state = provider(pair.first);

            //物品被取走或关卡重开后，不再显示进度和图标
            if (state.item.kind == ItemKind::Empty) {
                continue;
            }

            switch (state.phase) {
                case ProcessingPhase::Idle:
                    //放入物品但尚未按 F，不显示加工进度
                    break;

                case ProcessingPhase::Processing:
                    //人工加工离开范围后，后台进度不变，绿条自然保持不动
                    drawBar(drawing, state.progress, green);
                    break;

                case ProcessingPhase::Ready:
                    //完成勾表示当前物品已经可以取用
                    drawCheck(drawing);

                    //只有煮锅在烧焦前的最后一段时间显示红条
                    if (entry.canBurn &&
                        std::isfinite(burnWarningSeconds) &&
                        burnWarningSeconds > 0.0 &&
                        std::isfinite(state.secondsUntilBurnt) &&
                        state.secondsUntilBurnt >= 0.0 &&
                        state.secondsUntilBurnt <= burnWarningSeconds) {
                        const float warningProgress = static_cast<float>(
                            1.0 -
                            state.secondsUntilBurnt / burnWarningSeconds
                            );

                        drawBar(drawing, warningProgress, red);
                    }
                    break;

                case ProcessingPhase::Burnt:
                    //烧焦后，红条保持满格，并用叉替代完成勾
                    drawBar(drawing, 1.0f, red);
                    drawCross(drawing);
                    break;

                default:
                    break;
            }
        }
    }

    //画框图
    void CookingProgressView::drawBar(
        cocos2d::DrawNode* drawing,
        float progress,
        const cocos2d::Color4F& color
    ) {
        using cocos2d::Color4F;
        using cocos2d::Vec2;

        const float value = clampProgress(progress);

        //外框与空进度底色
        drawing->drawSolidRect(
            Vec2(-50.0f, -7.0f),
            Vec2(50.0f, 7.0f),
            Color4F(0.08f, 0.09f, 0.10f, 0.95f)
        );

        drawing->drawSolidRect(
            Vec2(-47.0f, -4.0f),
            Vec2(47.0f, 4.0f),
            Color4F(0.25f, 0.27f, 0.29f, 1.0f)
        );

        if (value > 0.0f) {
            drawing->drawSolidRect(
                Vec2(-47.0f, -4.0f),
                Vec2(-47.0f + 94.0f * value, 4.0f),
                color
            );
        }
    }

    //画勾
    void CookingProgressView::drawCheck(
        cocos2d::DrawNode* drawing
    ) {
        using cocos2d::Color4F;
        using cocos2d::Vec2;

        const Vec2 center(68.0f, 0.0f);
        const Color4F green(0.20f, 0.95f, 0.35f, 1.0f);

        drawing->drawSolidCircle(
            center, 13.0f, 0.0f, 24,
            Color4F(0.08f, 0.16f, 0.10f, 0.95f)
        );

        drawing->drawSegment(
            center + Vec2(-7.0f, 0.0f),
            center + Vec2(-2.0f, -5.0f),
            2.0f,
            green
        );

        drawing->drawSegment(
            center + Vec2(-2.0f, -5.0f),
            center + Vec2(8.0f, 7.0f),
            2.0f,
            green
        );
    }

    //画叉
    void CookingProgressView::drawCross(
        cocos2d::DrawNode* drawing
    ) {
        using cocos2d::Color4F;
        using cocos2d::Vec2;

        const Vec2 center(68.0f, 0.0f);
        const Color4F red(1.0f, 0.20f, 0.15f, 1.0f);

        drawing->drawSolidCircle(
            center, 13.0f, 0.0f, 24,
            Color4F(0.20f, 0.07f, 0.06f, 0.95f)
        );

        drawing->drawSegment(
            center + Vec2(-6.0f, -6.0f),
            center + Vec2(6.0f, 6.0f),
            2.0f,
            red
        );

        drawing->drawSegment(
            center + Vec2(-6.0f, 6.0f),
            center + Vec2(6.0f, -6.0f),
            2.0f,
            red
        );
    }

}