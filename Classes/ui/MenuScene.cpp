#include "ui/MenuScene.h"
#include "order/BackendHost.h"
#include "order/LevelConfig.h"
#include "order/OrdersHUD.h"
#include "order/RoundController.h"
#include "scene/KitchenScene.h"
#include "ui/PauseLayer.h"
#include "ui/GlobeSelector.h"
#include <string>
#include <algorithm>

USING_NS_CC;

namespace {
    const char* kFont = "Microsoft YaHei";//字体
    // 菜单文字统一使用系统微软雅黑和深青绿色。
    Label* makeUiLabel(const std::string& text, float fontSize) //文字内容，大小
    {
        auto* label = Label::createWithSystemFont(text, kFont, fontSize);
        label->setColor(Color3B(47, 80, 68));//颜色
        return label;
    }
}

Scene *MenuScene::createScene() {
  auto scene = Scene::create();
  scene->addChild(MenuScene::create());
  return scene;
}//创建一个scene类，创建一个layer类，把layer类的menuscene挂到scene上面，返回scene指针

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

    auto* cover = Sprite::create("ui/menu-cover.png");
    if (cover) {
        const auto imageSize = cover->getContentSize();

        cover->setScale(std::max(
            size.width / imageSize.width,
            size.height / imageSize.height
        ));

        cover->setPosition(
            size.width * 0.5f,
            size.height * 0.5f
        );

        _page->addChild(cover, -1);
    }

    // 创建三个操作按钮
    auto* singleItem = MenuItemLabel::create(
        makeUiLabel(u8"单人游戏", 36.0f),
        [this](Ref*) {
            _mode = kitchen::PlayMode::SinglePlayer;
            showLevelPage();
        }
    );

    auto* coopItem = MenuItemLabel::create(
        makeUiLabel(u8"双人合作", 36.0f),//文字
        [this](Ref*) {
            _mode = kitchen::PlayMode::LocalCoop;
            showLevelPage();//回调
        }
    );

    auto* quitLabel = makeUiLabel(u8"退出", 28.0f);
    quitLabel->setColor(Color3B(166, 99, 51));

    auto* quitItem = MenuItemLabel::create(
        quitLabel,
        [](Ref*) {
            Director::getInstance()->end();
        }
    );

    auto* menu = Menu::create(
        singleItem,
        coopItem,
        quitItem,
        nullptr
    );//菜单创建

    menu->alignItemsVerticallyWithPadding(24.0f);//排版为竖直，参数是间隔

    // 三个按钮统一放在封面左下方的留白区域
    menu->setPosition(
        size.width * 0.19f,
        size.height * 0.24f
    );

    _page->addChild(menu, 10);
}

void MenuScene::showLevelPage() {
  clearPage();
  const Size size = Director::getInstance()->getVisibleSize();

  // 选关页背景创建
  auto* background = LayerGradient::create(
      Color4B(215, 235, 222, 255),
      Color4B(255, 243, 220, 255),
      Vec2(0.0f, -1.0f)
  );

  background->setContentSize(size);
  _page->addChild(background, -100);

  const char *titleText = _mode == kitchen::PlayMode::LocalCoop
                              ? u8"双人合作 · 选择关卡"
                              : u8"单人游戏 · 选择关卡";
  auto* title = makeUiLabel(titleText, 48.0f);

  title->setPosition(
      size.width * 0.5f,
      size.height * 0.925f
  );

  _page->addChild(title, 20);

  auto* selector = GlobeSelector::create();

  if (!selector) {
      CCLOG("地球选关组件创建失败");
      return;
  }

  _page->addChild(selector);

  // 组件本身保持在原点，通过接口调整球体。
  selector->setGlobeCenter(Vec2(450.0f, 490.0f));
  selector->setGlobeRadius(300.0f);

  auto* preview = Node::create();
  preview->setPosition(Vec2(1110.0f, 490.0f));
  _page->addChild(preview, 10);

  selector->onPreview = [preview](int levelIndex) {
      const auto* info =
          GlobeSelector::getCountryInfo(levelIndex);

      if (!info) {
          return;
      }

      preview->stopAllActions();
      preview->removeAllChildren();

      auto* card = LayerColor::create(
          Color4B(255, 250, 236, 245),
          470.0f,
          540.0f
      );

      card->setPosition(Vec2(-235.0f, -270.0f));
      preview->addChild(card, -1);

      auto* title = makeUiLabel(info->name, 38.0f);
      title->setPosition(Vec2(0.0f, 185.0f));
      preview->addChild(title);

      auto* difficulty = Label::createWithSystemFont(
          info->difficulty,
          "Microsoft YaHei",
          32.0f
      );
      difficulty->setColor(Color3B(222, 147, 53));
      difficulty->setPosition(Vec2(0.0f, 130.0f));
      preview->addChild(difficulty);

      auto* image = Sprite::create(info->previewImage);

      if (image) {
          const auto imageSize = image->getContentSize();

          const float scale = std::min(
              390.0f / imageSize.width,
              260.0f / imageSize.height
          );

          image->setScale(scale);
          image->setPosition(Vec2(0.0f, -35.0f));
          preview->addChild(image);
      }

      const char* subtitle = u8"新手教学 · 从第一道寿司开始";

      if (levelIndex == 1) {
          subtitle = u8"老美快餐！！！";
      }
      else if (levelIndex == 2) {
          subtitle = u8"Chinese food！！！";
      }

      auto* hint = makeUiLabel(subtitle, 24.0f);
      hint->setColor(Color3B(150, 94, 48));
      hint->setPosition(Vec2(0.0f, -210.0f));
      preview->addChild(hint);

      preview->setScale(0.92f);
      preview->runAction(
          EaseBackOut::create(
              ScaleTo::create(0.20f, 1.0f)
          )
      );
      };

  selector->onChosen = [this](int levelIndex) {
      enterLevel(levelIndex);
      };

  // 打开选关页时，把日本转到正面并显示预览。
  selector->focusCountry(0);

  // 快捷入口只负责定位国家，点击地球上的图标后进入关卡。
  auto* countryMenu = Menu::create();
  countryMenu->setPosition(Vec2(size.width * 0.5f, 120.0f));

  for (int levelIndex = 0; levelIndex < 3; ++levelIndex) {
      const auto* info = GlobeSelector::getCountryInfo(levelIndex);
      if (!info) {
          continue;
      }

      auto* label = makeUiLabel(info->name, 32.0f);
      auto* item = MenuItemLabel::create(
          label,
          [selector, levelIndex](Ref*) {
              selector->focusCountry(levelIndex);
          }
      );
      countryMenu->addChild(item);
  }

  countryMenu->alignItemsHorizontallyWithPadding(70.0f);
  _page->addChild(countryMenu, 10);

  auto backItem =
      MenuItemLabel::create(
          makeUiLabel(u8"返回", 24.0f),
          [this](Ref*) {
              showStartPage();
          }
      );
  auto backMenu = Menu::create(backItem, nullptr);
  backMenu->setPosition(Vec2(80.f, 40.f));
  _page->addChild(backMenu);
}

void MenuScene::enterLevel(int index) 
{
  const std::vector<kitchen::LevelDef> levels = kitchen::defaultLevels();
  if (index < 0 || index >= static_cast<int>(levels.size())) {
    return;
  }

  const auto &level = levels[index];
  if (level.stage.layout.empty() || level.stage.background.empty())
    return;
  //取配置并检查关卡是否可进入

  auto *scene = KitchenScene::createForStage(level.stage, _mode);//用A的函数创建关卡场景，参数为一关的配置还有模式
  if (!scene) {
    auto *message = Label::createWithSystemFont("关卡资源加载失败", kFont, 20);
    message->setPosition(Director::getInstance()->getVisibleSize().width * 0.5f,
                         30.0f);
    _page->addChild(message);
    return;
  }

  // 把时钟挂到游戏场景上
  auto *controller = kitchen::RoundController::create(scene, level);
  scene->addChild(controller, 900);

  // B 的加工系统（必须早于 startRound，因为它要被 reset）
  auto *backendHost = BackendHost::create(scene, controller);
  scene->addChild(backendHost, 850);

  // 界面
  auto *hud = kitchen::OrdersHUD::create();
  hud->bind(controller);
  scene->addChild(hud, 1000);

  auto *pauseLayer = PauseLayer::create();
  pauseLayer->bind(controller);
  scene->addChild(pauseLayer, 1100);

  // 开局：会依次做 reset 后端、清空订单、重置角色视图
  controller->startRound();

  //从当前scene切换到新scene，并播放一个 0.3 秒的淡入淡出转场效果
  Director::getInstance()->replaceScene(TransitionFade::create(0.3f, scene));
}