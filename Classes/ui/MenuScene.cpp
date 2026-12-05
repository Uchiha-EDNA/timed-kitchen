#include "ui/MenuScene.h"
#include <string>
#include "scene/KitchenScene.h"   // 第一关要进 A 的场景
#include "ui/PauseLayer.h"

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

void MenuScene::enterLevel(int levelIndex) {
    if (levelIndex != 0) {
        auto toast = Label::createWithSystemFont(
            "第 " + std::to_string(levelIndex + 1) + " 关还在制作中", kFont, 12);
        toast->setPosition(Vec2(Director::getInstance()->getVisibleSize().width * 0.5f, 90.f));
        _page->addChild(toast, 10);
        toast->runAction(Sequence::create(FadeIn::create(0.1f), DelayTime::create(1.2f),
            FadeOut::create(0.3f), RemoveSelf::create(), nullptr));
        return;
    }
    auto scene = KitchenScene::createScene();
    auto pauseLayer = PauseLayer::create();
    scene->addChild(pauseLayer, 1000);   // zOrder 1000：盖在所有东西上面
    Director::getInstance()->replaceScene(TransitionFade::create(0.3f, scene));
}
