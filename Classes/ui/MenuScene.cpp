#include "order/LevelConfig.h"
#include "order/OrdersHUD.h"
#include "order/RoundController.h"
#include "ui/MenuScene.h"
#include <string>
#include "scene/KitchenScene.h"   // 第一关要进 A 的场景
#include "ui/PauseLayer.h"
#include "order/BackendHost.h"

USING_NS_CC;

namespace {
    const char* kFont = "Microsoft YaHei";
}

Scene* MenuScene::createScene() {
    auto scene = Scene::create();
    scene->addChild(MenuScene::create());
    return scene;
}

bool MenuScene::init() {
    if (!Layer::init()) return false;
    const Size size = Director::getInstance()->getVisibleSize();
    addChild(LayerColor::create(Color4B(30, 34, 42, 255), size.width, size.height), -10);
    showStartPage();
    return true;
}

void MenuScene::clearPage() {
    if (_page != nullptr) { _page->removeFromParent(); _page = nullptr; }
    _page = Node::create();
    addChild(_page, 1);
}

void MenuScene::showStartPage() {
    clearPage();
    const Size size = Director::getInstance()->getVisibleSize();

    auto title = Label::createWithSystemFont("限时餐厅", kFont, 72);
    title->setPosition(Vec2(size.width * 0.5f, size.height * 0.68f));
    _page->addChild(title);

    auto startItem = MenuItemLabel::create(
        Label::createWithSystemFont("开始游戏", kFont, 40),
        [this](Ref*) { showLevelPage(); });
    auto menu = Menu::create(startItem, nullptr);
    menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.36f));
    _page->addChild(menu);

    auto quitItem = MenuItemLabel::create(
        Label::createWithSystemFont("退出", kFont, 24),
        [](Ref*) { Director::getInstance()->end(); });
    auto quitMenu = Menu::create(quitItem, nullptr);
    quitMenu->setPosition(Vec2(size.width * 0.5f, size.height * 0.20f));
    _page->addChild(quitMenu);
}

void MenuScene::showLevelPage() {
    clearPage();
    const Size size = Director::getInstance()->getVisibleSize();

    auto title = Label::createWithSystemFont("选择关卡", kFont, 52);
    title->setPosition(Vec2(size.width * 0.5f, size.height * 0.78f));
    _page->addChild(title);

    Menu* menu = Menu::create();
    menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.50f));
    for (int i = 0; i < 3; ++i) {
        const int index = i;
        auto label = Label::createWithSystemFont("第 " + std::to_string(i + 1) + " 关", kFont, 32);
        auto item = MenuItemLabel::create(label, [this, index](Ref*) { enterLevel(index); });
        menu->addChild(item);
    }
    menu->alignItemsVerticallyWithPadding(18.f);
    _page->addChild(menu);

    auto backItem = MenuItemLabel::create(
        Label::createWithSystemFont("返回", kFont, 22),
        [this](Ref*) { showStartPage(); });
    auto backMenu = Menu::create(backItem, nullptr);
    backMenu->setPosition(Vec2(80.f, 40.f));
    _page->addChild(backMenu);
}

void MenuScene::enterLevel(int index) {
    const std::vector<kitchen::LevelDef> levels = kitchen::defaultLevels();
    if (index < 0 || index >= static_cast<int>(levels.size())) {
        return;
    }

    cocos2d::Scene* rawScene = KitchenScene::createScene();
    auto* scene = static_cast<KitchenScene*>(rawScene);

    // 1) 时钟与规则
    auto* controller = kitchen::RoundController::create(scene, levels[index]);
    rawScene->addChild(controller, 900);

    // 2) B 的加工系统（必须早于 startRound，因为它要被 reset）
    auto* backendHost = BackendHost::create(scene, controller);
    rawScene->addChild(backendHost, 850);

    // 3) 界面
    auto* hud = kitchen::OrdersHUD::create();
    hud->bind(controller);
    rawScene->addChild(hud, 1000);

    auto* pauseLayer = PauseLayer::create();
    pauseLayer->bind(controller);
    rawScene->addChild(pauseLayer, 1100);

    // 4) 开局：会依次做 reset 后端、清空订单、重置角色视图
    controller->startRound();

    Director::getInstance()->replaceScene(TransitionFade::create(0.3f, rawScene));
}