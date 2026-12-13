#include "ui/PauseLayer.h"

#include <functional>
#include <string>

#include "order/RoundController.h"
#include "scene/KitchenScene.h"
#include "ui/MenuScene.h"

USING_NS_CC;

namespace {
    const char* kFont = "Microsoft YaHei";

    MenuItemLabel* makeTextButton(const std::string& text, float fontSize,
        const std::function<void()>& callback) {
        auto* label = Label::createWithSystemFont(text, kFont, fontSize);
        return MenuItemLabel::create(label, [callback](Ref*) {
            if (callback) {
                callback();
            }
            });
    }
}  // namespace

bool PauseLayer::init() {
    if (!Layer::init()) {
        return false;
    }

    const Size size = Director::getInstance()->getVisibleSize();

    auto* pauseItem = makeTextButton("暂停", 22, [this]() { showPausePanel(); });
    auto* pauseMenu = Menu::create(pauseItem, nullptr);
    pauseMenu->setPosition(Vec2(size.width - 60.0f, size.height - 30.0f));
    addChild(pauseMenu, 10);

    _panel = Node::create();

    auto* mask = LayerColor::create(Color4B(0, 0, 0, 190), size.width, size.height);
    _panel->addChild(mask, 0);

    auto* title = Label::createWithSystemFont("已暂停", kFont, 48);
    title->setPosition(Vec2(size.width * 0.5f, size.height * 0.72f));
    _panel->addChild(title, 1);

    auto* hint = Label::createWithSystemFont("继续 / 重开本关 / 回主菜单", kFont, 18);
    hint->setColor(Color3B(200, 205, 215));
    hint->setPosition(Vec2(size.width * 0.5f, size.height * 0.64f));
    _panel->addChild(hint, 1);

    auto* resumeItem = makeTextButton("继续游戏", 30, [this]() { onResume(); });
    auto* restartItem = makeTextButton("重新开始", 26, [this]() { onRestart(); });
    auto* backItem = makeTextButton("返回菜单", 26, [this]() { onBackToMenu(); });

    auto* menu = Menu::create(resumeItem, restartItem, backItem, nullptr);
    menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.40f));
    menu->alignItemsVerticallyWithPadding(20.0f);
    _panel->addChild(menu, 2);

    _panel->setVisible(false);
    addChild(_panel, 100);

    _maskListener = EventListenerTouchOneByOne::create();
    _maskListener->setSwallowTouches(true);
    _maskListener->onTouchBegan = [](Touch*, Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(_maskListener, _panel);
    _maskListener->setEnabled(false);

    auto* keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode code, Event*) {
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
            // 已结算时 ESC 不响应，避免弹出暂停面板。
            if (_controller != nullptr && !_controller->isPlaying() && !_paused) {
                return;
            }
            if (_paused) {
                hidePausePanel();
            }
            else {
                showPausePanel();
            }
        }
        };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);

    return true;
}

void PauseLayer::bind(kitchen::RoundController* controller) {
    _controller = controller;
}

KitchenScene* PauseLayer::kitchenScene() const {
    return dynamic_cast<KitchenScene*>(getScene());
}

void PauseLayer::showPausePanel() {
    if (_paused) {
        return;
    }
    // 结算中（或尚未开局）不允许打开暂停面板。
    if (_controller != nullptr && !_controller->isPlaying()) {
        return;
    }
    _paused = true;
    _panel->setVisible(true);
    if (_maskListener != nullptr) {
        _maskListener->setEnabled(true);
    }

    if (_controller != nullptr) {
        _controller->pauseGame();     // 关卡/订单/加工一并暂停
    }
    else if (KitchenScene* scene = kitchenScene()) {
        scene->setGameplayPaused(true);
    }
}

void PauseLayer::hidePausePanel() {
    if (!_paused) {
        return;
    }
    _paused = false;
    _panel->setVisible(false);
    if (_maskListener != nullptr) {
        _maskListener->setEnabled(false);
    }

    if (_controller != nullptr) {
        _controller->resumeGame();
    }
    else if (KitchenScene* scene = kitchenScene()) {
        scene->setGameplayPaused(false);
    }
}

void PauseLayer::onResume() {
    hidePausePanel();
}

void PauseLayer::onRestart() {
    if (_controller != nullptr) {
        _controller->restartRound();
    }
    else if (KitchenScene* scene = kitchenScene()) {
        scene->resetRoundView();
    }
    hidePausePanel();
}

void PauseLayer::onBackToMenu() {
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.3f, MenuScene::createScene()));
}