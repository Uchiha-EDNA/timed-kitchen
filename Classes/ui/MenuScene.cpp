#include "ui/MenuScene.h"
#include "order/BackendHost.h"
#include "order/LevelConfig.h"
#include "order/OrdersHUD.h"
#include "order/RoundController.h"
#include "scene/KitchenScene.h"
#include "ui/PauseLayer.h"
#include <string>

USING_NS_CC;

namespace {
const char *kFont = "Microsoft YaHei";
}

Scene *MenuScene::createScene() {
  auto scene = Scene::create();
  scene->addChild(MenuScene::create());
  return scene;
}

bool MenuScene::init() {
  if (!Layer::init())
    return false;
  const Size size = Director::getInstance()->getVisibleSize();
  addChild(
      LayerColor::create(Color4B(30, 34, 42, 255), size.width, size.height),
      -10);
  showStartPage();
  return true;
}

void MenuScene::clearPage() {
  if (_page != nullptr) {
    _page->removeFromParent();
    _page = nullptr;
  }
  _page = Node::create();
  addChild(_page, 1);
}

void MenuScene::showStartPage() {
  clearPage();
  const Size size = Director::getInstance()->getVisibleSize();

  auto title = Label::createWithSystemFont("限时餐厅", kFont, 72);
  title->setPosition(Vec2(size.width * 0.5f, size.height * 0.68f));
  _page->addChild(title);

  auto *singleItem = MenuItemLabel::create(
      Label::createWithSystemFont(u8"单人游戏", kFont, 38), [this](Ref *) {
        _mode = kitchen::PlayMode::SinglePlayer;
        showLevelPage();
      });

  auto *coopItem = MenuItemLabel::create(
      Label::createWithSystemFont(u8"双人合作", kFont, 38), [this](Ref *) {
        _mode = kitchen::PlayMode::LocalCoop;
        showLevelPage();
      });

  auto *menu = Menu::create(singleItem, coopItem, nullptr);
  menu->alignItemsVerticallyWithPadding(12.0f);
  menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.41f));
  _page->addChild(menu);

  auto quitItem =
      MenuItemLabel::create(Label::createWithSystemFont("退出", kFont, 24),
                            [](Ref *) { Director::getInstance()->end(); });
  auto quitMenu = Menu::create(quitItem, nullptr);
  quitMenu->setPosition(Vec2(size.width * 0.5f, size.height * 0.20f));
  _page->addChild(quitMenu);
}

void MenuScene::showLevelPage() {
  clearPage();
  const Size size = Director::getInstance()->getVisibleSize();

  const char *titleText = _mode == kitchen::PlayMode::LocalCoop
                              ? u8"双人合作 · 选择关卡"
                              : u8"单人游戏 · 选择关卡";
  auto *title = Label::createWithSystemFont(titleText, kFont, 52);
  title->setPosition(Vec2(size.width * 0.5f, size.height * 0.78f));
  _page->addChild(title);

  Menu *menu = Menu::create();
  menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.50f));
  const auto levels = kitchen::defaultLevels();
  for (const auto &level : levels) {
    std::string text = level.title;
    if (level.stage.layout.empty())
      text += "（地图待配置）";
    else if (level.pool.empty())
      text += "（练习）";
    auto label = Label::createWithSystemFont(text, kFont, 32);
    const int index = level.index;
    auto item = MenuItemLabel::create(
        label, [this, index](Ref *) { enterLevel(index); });
    item->setEnabled(!level.stage.layout.empty());
    menu->addChild(item);
  }
  menu->alignItemsVerticallyWithPadding(18.f);
  _page->addChild(menu);

  auto backItem =
      MenuItemLabel::create(Label::createWithSystemFont("返回", kFont, 22),
                            [this](Ref *) { showStartPage(); });
  auto backMenu = Menu::create(backItem, nullptr);
  backMenu->setPosition(Vec2(80.f, 40.f));
  _page->addChild(backMenu);
}

void MenuScene::enterLevel(int index) {
  const std::vector<kitchen::LevelDef> levels = kitchen::defaultLevels();
  if (index < 0 || index >= static_cast<int>(levels.size())) {
    return;
  }

  const auto &level = levels[index];
  if (level.stage.layout.empty() || level.stage.background.empty())
    return;
  auto *scene = KitchenScene::createForStage(level.stage, _mode);
  if (!scene) {
    auto *message = Label::createWithSystemFont("关卡资源加载失败", kFont, 20);
    message->setPosition(Director::getInstance()->getVisibleSize().width * 0.5f,
                         30.0f);
    _page->addChild(message);
    return;
  }

  // 1) 时钟与规则
  auto *controller = kitchen::RoundController::create(scene, level);
  scene->addChild(controller, 900);

  // 2) B 的加工系统（必须早于 startRound，因为它要被 reset）
  auto *backendHost = BackendHost::create(scene, controller);
  scene->addChild(backendHost, 850);

  // 3) 界面
  auto *hud = kitchen::OrdersHUD::create();
  hud->bind(controller);
  scene->addChild(hud, 1000);

  auto *pauseLayer = PauseLayer::create();
  pauseLayer->bind(controller);
  scene->addChild(pauseLayer, 1100);

  // 4) 开局：会依次做 reset 后端、清空订单、重置角色视图
  controller->startRound();

  Director::getInstance()->replaceScene(TransitionFade::create(0.3f, scene));
}