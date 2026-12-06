#include "ui/PauseLayer.h"

#include <functional>
#include <string>

#include "scene/KitchenScene.h"   // A 的场景（只用它的两个公开函数）
#include "ui/MenuScene.h"         // 返回菜单用

USING_NS_CC;

namespace {
    const char* kFont = "Microsoft YaHei";

    MenuItemLabel* makeTextButton(const std::string& text, float fontSize,
        const std::function<void()>& callback) {
        auto label = Label::createWithSystemFont(text, kFont, fontSize);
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

    // ---------- 常驻：右上角“暂停”按钮 ----------
    auto pauseItem = makeTextButton("暂停", 22, [this]() { showPausePanel(); });
    auto pauseMenu = Menu::create(pauseItem, nullptr);
    pauseMenu->setPosition(Vec2(size.width - 60.f, size.height - 30.f));
    addChild(pauseMenu, 10);

    // ---------- 半透明面板（初始隐藏） ----------
    _panel = Node::create();

    auto mask = LayerColor::create(Color4B(0, 0, 0, 190), size.width, size.height);
    _panel->addChild(mask, 0);

    auto title = Label::createWithSystemFont("已暂停", kFont, 48);
    title->setPosition(Vec2(size.width * 0.5f, size.height * 0.72f));
    _panel->addChild(title);

    auto hint = Label::createWithSystemFont("继续 / 重开本关 / 回主菜单", kFont, 18);
    hint->setColor(Color3B(200, 205, 215));
    hint->setPosition(Vec2(size.width * 0.5f, size.height * 0.64f));
    _panel->addChild(hint);

    auto resumeItem = makeTextButton("继续游戏", 30, [this]() { onResume(); });
    auto restartItem = makeTextButton("重新开始", 26, [this]() { onRestart(); });
    auto backItem = makeTextButton("返回菜单", 26, [this]() { onBackToMenu(); });

    auto menu = Menu::create(resumeItem, restartItem, backItem, nullptr);
    menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.40f));
    menu->alignItemsVerticallyWithPadding(20.f);
    _panel->addChild(menu, 2);

    _panel->setVisible(false);
    addChild(_panel, 100);

    // 遮罩吞掉点击（只在面板显示时启用）
    _maskListener = EventListenerTouchOneByOne::create();
    _maskListener->setSwallowTouches(true);
    _maskListener->onTouchBegan = [](Touch*, Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(_maskListener, _panel);
    _maskListener->setEnabled(false);

    // ESC 切换暂停
    auto keyboard = EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](EventKeyboard::KeyCode code, Event*) {
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE) {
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

KitchenScene* PauseLayer::kitchenScene() const {
    return dynamic_cast<KitchenScene*>(getScene());
}

void PauseLayer::showPausePanel() {
    if (_paused) {
        return;
    }
    _paused = true;
    _panel->setVisible(true);
    if (_maskListener != nullptr) {
        _maskListener->setEnabled(true);
    }
    if (KitchenScene* scene = kitchenScene()) {
        scene->setGameplayPaused(true);   // 让 A 的场景停下（清按键 + 冻结 update）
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
    if (KitchenScene* scene = kitchenScene()) {
        scene->setGameplayPaused(false);
    }
}

void PauseLayer::onResume() {
    hidePausePanel();
}

void PauseLayer::onRestart() {
    auto scene = kitchenScene();
    if (scene != nullptr) {
        scene->resetRoundView();   // 角色回出生点、清空手持物
    }
    hidePausePanel();              // 顺便恢复移动
}

void PauseLayer::onBackToMenu() {
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.3f, MenuScene::createScene()));
}