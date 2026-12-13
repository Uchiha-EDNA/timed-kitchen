#include "order/ResultLayer.h"

#include <string>

#include "order/RoundController.h"
#include "ui/MenuScene.h"

USING_NS_CC;

namespace kitchen {
    namespace {
        const char* kFont = "Microsoft YaHei";
    }

    ResultLayer* ResultLayer::create(RoundController* controller) {
        auto* layer = new ResultLayer();
        if (layer != nullptr && layer->initWithController(controller)) {
            layer->autorelease();
            return layer;
        }
        delete layer;
        return nullptr;
    }

    bool ResultLayer::initWithController(RoundController* controller) {
        if (!Layer::init()) {
            return false;
        }
        _controller = controller;

        const Size size = Director::getInstance()->getVisibleSize();

        auto* mask = LayerColor::create(Color4B(0, 0, 0, 205), size.width, size.height);
        addChild(mask, 0);

        // 结算面板必须吞掉触摸，否则点击会穿透到下面的暂停按钮。
        auto* blocker = EventListenerTouchOneByOne::create();
        blocker->setSwallowTouches(true);
        blocker->onTouchBegan = [](Touch*, Event*) { return true; };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(blocker, mask);

        int score = 0;
        int target = 0;
        bool passed = false;
        int completed = 0;
        int failed = 0;
        if (_controller != nullptr) {
            const auto& orders = _controller->orders();
            score = orders.score();
            target = orders.level().targetScore;
            passed = orders.passed();
            completed = orders.completedCount();
            failed = orders.failedCount();
        }

        auto* title = Label::createWithSystemFont(passed ? "达标！" : "未达标", kFont, 56);
        title->setColor(passed ? Color3B(120, 220, 150) : Color3B(235, 120, 120));
        title->setPosition(Vec2(size.width * 0.5f, size.height * 0.74f));
        addChild(title, 1);

        auto* detail = Label::createWithSystemFont(
            StringUtils::format("得分 %d / 目标 %d\n完成 %d 单    超时 %d 单", score, target, completed, failed),
            kFont, 24);
        detail->setAlignment(TextHAlignment::CENTER);
        detail->setPosition(Vec2(size.width * 0.5f, size.height * 0.56f));
        addChild(detail, 1);

        auto* restartItem = MenuItemLabel::create(
            Label::createWithSystemFont("重新开始", kFont, 28),
            [this](Ref*) { onRestart(); });
        auto* backItem = MenuItemLabel::create(
            Label::createWithSystemFont("返回菜单", kFont, 28),
            [this](Ref*) { onBackToMenu(); });

        auto* menu = Menu::create(restartItem, backItem, nullptr);
        menu->alignItemsVerticallyWithPadding(18.0f);
        menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.34f));
        addChild(menu, 1);

        return true;
    }

    void ResultLayer::onRestart() {
        if (_controller != nullptr) {
            _controller->restartRound();
        }
        removeFromParent();
    }

    void ResultLayer::onBackToMenu() {
        Director::getInstance()->replaceScene(
            TransitionFade::create(0.3f, MenuScene::createScene()));
    }

}  // namespace kitchen