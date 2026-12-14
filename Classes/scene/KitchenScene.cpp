#include "KitchenScene.h"
#include "common/KitchenBridge.h"
#include "player/Player.h"
#include <utility>

USING_NS_CC;

namespace {
// 把自己的Point转为Cocos2d-x 的 Vec2
Vec2 vectorOf(kitchen::Point p) { return Vec2(p.x, p.y); }
// 把 Vec2 转回地图的 Point
kitchen::Point pointOf(Vec2 v) { return kitchen::Point(v.x, v.y); }
// 在指定的 DrawNode 上，用指定颜色画一个矩形边框
void outline(DrawNode *node, const kitchen::Box &box, const Color4F &color) {
  node->drawRect(Vec2(box.x, box.y),
                 Vec2(box.x + box.width, box.y + box.height), color);
}
// 工位有至少三个轮廓点时，画闭合多边形;否则使用 bounds 画矩形
void drawStationOutline(DrawNode *node, const kitchen::Station &station,
                        const Color4F &color) {
  std::vector<Vec2> points;
  for (const auto &point : station.outline)
    points.push_back(vectorOf(point));
  if (points.size() >= 3)
    node->drawPoly(points.data(), static_cast<unsigned int>(points.size()),
                   true, color);
  else
    outline(node, station.bounds, color);
}
} // namespace

Scene *KitchenScene::createScene() { return KitchenScene::create(); }

KitchenScene *KitchenScene::createForStage(const kitchen::KitchenStage &stage,
                                           kitchen::PlayMode mode) {
  auto *scene = new KitchenScene();
  if (scene->initForStage(stage, mode)) {
    scene->autorelease();
    return scene;
  }
  delete scene;
  return nullptr;
}

bool KitchenScene::init() {
  return initForStage(kitchen::japaneseKitchen(),
                      kitchen::PlayMode::SinglePlayer);
}

bool KitchenScene::initForStage(const kitchen::KitchenStage &stage,
                                kitchen::PlayMode mode) {
  if (!Scene::init())
    return false;
  const auto visible = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  const auto center = origin + Vec2(visible.width / 2, visible.height / 2);
  // 当前关卡提供地图图片和地图数据。
  std::string error;
  const auto json = FileUtils::getInstance()->getStringFromFile(stage.layout);
  auto background = Sprite::create(stage.background);
  std::vector<kitchen::StationDefinition> definitions;
  if (!_layout.parse(json, error) || !background ||
      !kitchen::makeStationDefinitions(_layout, definitions, error)) {
    CCLOG("厨房地图加载失败：%s，%s", stage.background.c_str(), error.c_str());
    return false;
  }

  // 2、建立地图坐标
  _world = Node::create(); // 创建world
  // 计算地图放进可见画面所需的缩放比例
  const float scaleX = visible.width / _layout.width;
  const float scaleY = visible.height / _layout.height;
  const float scale =
      scaleX < scaleY ? scaleX : scaleY; // 取横向、纵向比例中较小的那个
  // 缩放并居中整个地图节点
  _world->setScale(scale);
  _world->setPosition(center -
                      Vec2(_layout.width, _layout.height) * (scale / 2));
  addChild(_world);
  background->setAnchorPoint(Vec2::ZERO);
  background->setScaleX(_layout.width / background->getContentSize().width);
  background->setScaleY(_layout.height / background->getContentSize().height);
  background->getTexture()->setAntiAliasTexParameters();
  _world->addChild(background);
  // 按关卡配置创建一位或两位厨师，每人各有一个工位选框。
  _players[0].node = Player::createForStage(stage);
  if (!_players[0].node)
    return false;
  _players[0].spawn = vectorOf(_layout.spawn);

  if (mode == kitchen::PlayMode::LocalCoop) {
    // 出生点从图片左上角坐标转换为游戏坐标。
    const kitchen::Point secondSpawn(stage.secondSpawn[0],
                                     _layout.height - stage.secondSpawn[1]);
    if (!_layout.canStand(secondSpawn, _layout.playerRadius)) {
      CCLOG("第二位厨师的出生点不可达：%.1f，%.1f", stage.secondSpawn[0],
            stage.secondSpawn[1]);
      return false;
    }

    auto secondStage = stage;
    secondStage.chef = stage.secondChef;
    _players[1].node = Player::createForStage(secondStage);
    if (!_players[1].node)
      return false;
    _players[1].spawn = vectorOf(secondSpawn);
  }

  for (auto &player : _players) {
    if (player.node) {
      player.highlight = DrawNode::create();
      _world->addChild(player.highlight, 2);
      _world->addChild(player.node, 5);
    }
  }

  auto *secondAnchor =
      _players[1].node ? _players[1].node->getHeldItemAnchor() : nullptr;
  _plateView.mount(_world, _players[0].node->getHeldItemAnchor(), _layout,
                   secondAnchor);

  _debug = DrawNode::create(); // 辅助线
  _world->addChild(_debug, 10);
  // 进度条与地图使用同一个坐标系，随地图一起缩放。
  _cookingProgressView = kitchen::CookingProgressView::create(_layout);

  if (_cookingProgressView == nullptr) {
    return false;
  }

  _world->addChild(_cookingProgressView, 20);

  // 4、创建顶部提示界面
  auto bar = LayerColor::create(Color4B(20, 25, 31, 220), visible.width,
                                68); // 半透明背景条
  bar->setPosition(origin + Vec2(0, visible.height - 68));
  addChild(bar, 50);
  // 固定的操作说明
  auto controls = Label::createWithSystemFont(
      _players[1].node
          ? u8"P1 WASD  E取放/F加工   P2 方向键  J取放/K加工   F1辅助线 / R归位"
          : u8"WASD / 方向键：移动  E：拾取/放置  F：加工  F1：辅助线  "
            u8"R：角色归位",
      "Microsoft YaHei", 18);
  controls->setAnchorPoint(Vec2(0, 1));
  controls->setPosition(origin + Vec2(14, visible.height - 8));
  addChild(controls, 51);
  // 动态提示 _hint
  _hint = Label::createWithSystemFont("", "Microsoft YaHei", 18);
  _hint->setAnchorPoint(Vec2(0, 1));
  _hint->setPosition(origin + Vec2(14, visible.height - 38));
  addChild(_hint, 51);
  // 这些界面节点直接放在场景上，因此使用画面坐标，而不是地图坐标

  // 5、注册键盘回调
  auto keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event *) {
    onKeyPressed(key); // 按下时调用 onKeyPressed()
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event *) {
    _keys.erase(key); // 松开时，从 _keys 删除该按键
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32) ||                               \
    (CC_TARGET_PLATFORM == CC_PLATFORM_MAC) ||                                 \
    (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
  // 6、注册窗口焦点回调：减少切换窗口后人物仍然一直走的情况
  auto lostFocus = EventListenerCustom::create(
      GLViewImpl::EVENT_WINDOW_UNFOCUSED, [this](EventCustom *) {
        _focused = false; // 失去焦点时：设置 _focused = false，清空按键
        _keys.clear();
      });
  auto gotFocus = EventListenerCustom::create(
      GLViewImpl::EVENT_WINDOW_FOCUSED, [this](EventCustom *) {
        _focused = true; // 恢复焦点时：设置 _focused = true，再次清空按键
        _keys.clear();
      });
  _eventDispatcher->addEventListenerWithSceneGraphPriority(lostFocus, this);
  _eventDispatcher->addEventListenerWithSceneGraphPriority(gotFocus, this);
#endif
  resetPlayer();
  scheduleUpdate(); // 让引擎以后每帧调用 update()
  return true;
}

// 处理一次按下事件
void KitchenScene::onKeyPressed(EventKeyboard::KeyCode key) {
  /*窗口是否有焦点。
    是否暂停。
    玩家是否存在。
    这个键是否已经记录为按住*/
  if (!_focused || _paused || !_players[0].node ||
      !_keys.insert(key)
           .second) // 判断是不是本次新按下，避免键盘长按重复触发 E、F 等操作
    return;
  using Key = EventKeyboard::KeyCode;
  if (key == Key::KEY_F1) { // 切换辅助线显示，调用 refreshDebug()
    _debugVisible = !_debugVisible;
    refreshDebug();
  } else if (key == Key::KEY_R) {
    resetPlayer();                // 调用 resetPlayer()
  } else if (key == Key::KEY_E) { // 调用 interact(PickOrPlace)
    interact(0, kitchen::InteractionAction::PickOrPlace);
  } else if (key == Key::KEY_F) {
    interact(0, kitchen::InteractionAction::Process);
  } else if (_players[1].node && key == Key::KEY_J) {
    interact(1, kitchen::InteractionAction::PickOrPlace);
  } else if (_players[1].node && key == Key::KEY_K) {
    interact(1, kitchen::InteractionAction::Process);
  }
}
// 每帧更新玩家移动（！！当前没有推进 B 的加工系统）
void KitchenScene::update(float dt) {
  refreshCookingProgress();
  if (!_players[0].node || _paused || !_focused)
    return; // 如果没有玩家、场景暂停或窗口失焦，就返回

  if (_frameProvider) { // 如果 C 已注册时间提供器，读取 C 的时间
    const auto frame = _frameProvider();
    if (frame.paused) { // 如果 C 的时间表明暂停，清空按键并返回
      _keys.clear();
      return;
    }
    dt = static_cast<float>(
        frame.deltaSeconds); // 用 C 的 deltaSeconds 替换引擎传入的 dt
  }
  using Key = EventKeyboard::KeyCode;
  const bool cooperative = _players[1].node != nullptr;
  const auto down = [this](Key key) { return _keys.count(key) != 0; };
  const auto firstDown = [&](Key letter, Key arrow) {
    return down(letter) || (!cooperative && down(arrow));
  };
  const Vec2 directions[] = {
      {static_cast<float>(firstDown(Key::KEY_D, Key::KEY_RIGHT_ARROW)) -
           firstDown(Key::KEY_A, Key::KEY_LEFT_ARROW),
       static_cast<float>(firstDown(Key::KEY_W, Key::KEY_UP_ARROW)) -
           firstDown(Key::KEY_S, Key::KEY_DOWN_ARROW)},
      {static_cast<float>(down(Key::KEY_RIGHT_ARROW)) -
           down(Key::KEY_LEFT_ARROW),
       static_cast<float>(down(Key::KEY_UP_ARROW)) -
           down(Key::KEY_DOWN_ARROW)}};

  bool updatedPosition = false;
  for (std::size_t i = 0; i < _players.size(); ++i) {
    auto *node = _players[i].node;
    const Vec2 direction = directions[i];
    if (!node || direction.lengthSquared() == 0.0f)
      continue;

    node->setFacing(direction);
    // 根据当前玩家的下标找到另一位玩家。
    const auto *other = _players[1 - i].node;

    // 获取另一位玩家的脚底位置。
    const auto otherFeet =
        other ? pointOf(other->getPosition()) : kitchen::Point{};

    // 将另一位玩家的位置传入移动碰撞检测。
    const auto next = _layout.move(
        pointOf(node->getPosition()), pointOf(direction), _layout.playerSpeed,
        dt, _layout.playerRadius, other ? &otherFeet : nullptr);
    node->setPosition(vectorOf(next));
    refreshTarget(i);
    updatedPosition = true;
  }
  if (updatedPosition) {
    // 两位玩家移动结束后重新判断前后关系
    refreshPlayerDepth();
    // 更新调试辅助线
    refreshDebug();
  }
}
// 根据玩家脚底的纵坐标决定人物遮挡关系。
void KitchenScene::refreshPlayerDepth() {

  // 分别取得两位玩家。
  auto *first = _players[0].node;
  auto *second = _players[1].node;

  // 单人模式下直接返回。
  if (!first || !second)
    return;

  // 游戏坐标中，脚底越靠下，Y 坐标越小。
  const bool firstInFront = first->getPositionY() <= second->getPositionY();

  // 靠前的人物使用第6层，靠后的人物使用第5层。
  first->setLocalZOrder(firstInFront ? 6 : 5);
  second->setLocalZOrder(firstInFront ? 5 : 6);
}

void KitchenScene::setPlayerHint(std::size_t playerIndex,
                                 const std::string &message) {
  if (_players[1].node)
    _hint->setString(std::string(playerIndex == 0 ? "P1 " : "P2 ") + message);
  else
    _hint->setString(message);
}

// 两位厨师独立寻找和高亮自己的工位。
void KitchenScene::refreshTarget(std::size_t playerIndex) {
  auto &player = _players[playerIndex];
  kitchen::Point selectedInteraction;
  const int selected = _layout.findStation(pointOf(player.node->getPosition()),
                                           pointOf(player.node->getFacing()),
                                           105, &selectedInteraction);
  const Color4F color = playerIndex == 0 ? Color4F(1, 0.85f, 0.10f, 1)
                                         : Color4F(0.15f, 0.85f, 1.0f, 1);
  player.highlight->clear();
  if (selected >= 0) {
    const auto &station = _layout.stations[selected];
    drawStationOutline(player.highlight, station, color);
    player.highlight->drawSolidCircle(vectorOf(selectedInteraction), 5, 0, 16,
                                      color);
  }
  if (selected != player.selected) {
    player.selected = selected;
    const char *keys =
        playerIndex == 0 ? u8"  |  按 E / F 交互" : u8"  |  按 J / K 交互";
    setPlayerHint(playerIndex,
                  selected < 0
                      ? u8"走近工位并面向它，查看交互提示。"
                      : u8"已选中：" + _layout.stations[selected].label + keys);
  }
}

// 更新 F1 调试辅助线：先清空旧线条。如果辅助线关闭，直接返回
void KitchenScene::refreshDebug() {
  _debug->clear();
  if (!_debugVisible)
    return;
  std::vector<Vec2> vertices;
  /*
| 绿色线       | 地板可行走边界 |
| 红色线       | 柜台障碍物 |
| 蓝色线及点   | 工位轮廓、主交互点和额外交互点 |
| 白色圆圈     | 玩家与地图的碰撞范围 |
| 橙色圆圈     | 玩家与玩家的碰撞范围 |*/
  for (const auto &point : _layout.floor)
    vertices.push_back(vectorOf(point));
  _debug->drawPoly(vertices.data(), static_cast<unsigned int>(vertices.size()),
                   true, Color4F(0.2f, 1, 0.35f, 1));
  for (const auto &obstacle : _layout.obstacles)
    outline(_debug, obstacle, Color4F(1, 0.25f, 0.25f, 1));
  for (const auto &station : _layout.stations) {
    drawStationOutline(_debug, station, Color4F(0.2f, 0.75f, 1, 0.8f));
    _debug->drawDot(vectorOf(station.interaction), 5,
                    Color4F(0.2f, 0.75f, 1, 1));
    // 显示工位的所有额外交互点。
    for (const auto &approach : station.extraApproaches) {
      _debug->drawDot(vectorOf(approach.interaction), 5,
                      Color4F(0.2f, 0.75f, 1, 1));
    }
  }
  //=========增加碰撞范围的显示======
  for (const auto &player : _players) {
    if (!player.node)
      continue;
    // 白色圆圈表示人物与地图之间的碰撞范围
    _debug->drawCircle(player.node->getPosition(), _layout.playerRadius, 0, 32,
                       false, Color4F(1, 1, 1, 1));

    // 橙色圆圈表示两个玩家之间的碰撞范围
    if (_players[1].node) {
      _debug->drawCircle(player.node->getPosition(), _layout.playerBodyRadius,
                         0, 32, false, Color4F(1, 0.55f, 0.1f, 1));
    }
  }
}

// 按玩家下标分发取放和加工操作。
void KitchenScene::interact(std::size_t playerIndex,
                            kitchen::InteractionAction action) {
  auto &player = _players[playerIndex];
  if (!player.node)
    return;
  refreshTarget(playerIndex);
  if (player.selected < 0) { // 没有目标时，显示靠近并调整朝向的提示
    setPlayerHint(playerIndex, u8"面前没有可交互的工位，请靠近并调整朝向。");
    return;
  }
  const auto &station = _layout.stations[player.selected];
  CCLOG("Station interaction: %s (%s)", station.id.c_str(),
        station.kind.c_str());
  if (!_interactionHandler) {
    setPlayerHint(
        playerIndex,
        u8"已定位「" + station.label +
            u8"」；尚未接入 B 的加工系统。"); // 没有 B
                                              // 的交互回调时，显示“尚未接入
                                              // B 的加工系统”
    return;
  }
  if (!_frameProvider) { // 没有 C 的时间提供器时，显示“尚未连接 C 的游戏时间“
    setPlayerHint(playerIndex, u8"尚未连接 C 的游戏时间，本次操作未执行。");
    return;
  }
  // 创建请求，填写工位编号、动作和时间
  kitchen::InteractionRequest request;
  request.stationId = station.id;
  request.action = action;
  request.frame = _frameProvider();
  if (request.frame.paused) { // 如果时间快照表示暂停，拒绝执行
    setPlayerHint(playerIndex, u8"游戏已暂停，本次操作未执行。");
    return;
  }
  // 调用交互回调
  /*把：
    - “对哪个工位做什么”。
    - “玩家真正拿着的那个物品”。
    一起交给 B。
  */
  if (request.action == kitchen::InteractionAction::PickOrPlace &&
      player.node->heldItem().kind == kitchen::ItemKind::Empty &&
      _plateView.isEmptySource(request.stationId)) {
    setPlayerHint(playerIndex, u8"这摞盘子已取完。");
    return;
  }
  const auto result = _interactionHandler(request, player.node->heldItem());
  // 只刷新操作者的手持图层，两人仍共用同一个盘堆库存。
  if (result.success && _cleanPlateCountProvider) {
    _plateView.sync(_cleanPlateCountProvider(), request.stationId,
                    player.node->heldItem(), playerIndex);
  }
  // 出餐成功后读取出餐口的脏盘
  const bool showsStationPlate =
      station.kind == "emptyArea" || station.kind == "servingArea";
  if (result.success && showsStationPlate && _stationItemProvider) {
    _plateView.syncCounterPlate(station, _stationItemProvider(station.id));
  }
  setPlayerHint(playerIndex,
                result.message.empty()
                    ? (result.success ? u8"操作成功。" : u8"操作失败。")
                    : result.message);
  // 按 E 取走物品或按 F 开始加工后，立即刷新显示。
  refreshCookingProgress();
}

// 让所有厨师归位并保留各自的手持物。
void KitchenScene::resetPlayer() {
  _keys.clear();
  for (std::size_t i = 0; i < _players.size(); ++i) {
    auto &player = _players[i];
    if (!player.node)
      continue;
    player.node->setPosition(player.spawn);
    player.node->setFacing(Vec2(0, 1));
    player.selected = -2; // 即使两人都没选中，也会更新当前提示。
    refreshTarget(i);
  }
  refreshPlayerDepth(); // 玩家归位时调整图层的上下层级关系
  refreshDebug();       // 刷新高亮和辅助线
}

// 设置 _paused，并清空当前按键：不会自动暂停 B 的锅、C 的订单或分数系统
void KitchenScene::setGameplayPaused(bool paused) {
  _paused = paused;
  _keys.clear();
}

// 重开时先清空两人的手持物，再让厨师归位。
void KitchenScene::resetRoundView() {
  for (auto &player : _players) {
    if (player.node)
      player.node->clearHeldItem();
  }

  _plateView.reset(_cleanPlateCountProvider ? _cleanPlateCountProvider() : 0);

  resetPlayer();
  // 后台重置完成后，清除上一局留下的进度条和图标。
  refreshCookingProgress();
} // 只处理 A 这部分视图和玩家状态

// 保存 B 提供的交互函数
void KitchenScene::setStationInteractionHandler(
    kitchen::InteractionHandler handler) {
  _interactionHandler = std::move(handler);
} // 保存回调，并没有立即执行它
// 以后玩家按 E/F，才会在 interact() 中调用

void KitchenScene::setCleanPlateCountProvider(std::function<int()> provider) {
  _cleanPlateCountProvider = std::move(provider);
}

// 刷新台面
void KitchenScene::setStationItemProvider(StationItemProvider provider) {
  _stationItemProvider = std::move(provider);
}

// 保存 C 提供的时间读取函数
void KitchenScene::setGameFrameProvider(kitchen::GameFrameProvider provider) {
  _frameProvider = std::move(provider);
}

void KitchenScene::setStationSnapshotProvider(
    kitchen::CookingProgressView::SnapshotProvider provider,
    double burnWarningSeconds) {
  _stationSnapshotProvider = std::move(provider);
  _burnWarningSeconds = burnWarningSeconds;

  refreshCookingProgress();
}
// 根据后台状态刷新两类画面
// 1、加工进度条和状态显示      2、工位上实际摆放的食材或杯子
void KitchenScene::refreshCookingProgress() {
  // 确认进度视图已经创建
  if (_cookingProgressView == nullptr) { // 负责显示加工进度的指针
    return;
  }
  // 刷新加工状态
  /*
    _stationSnapshotProvider 是用来按工位 ID 查询后台状态的函数
    _burnWarningSeconds 是烧焦预警使用的秒数阈值
        例如传入 5.0，视图就可以用剩余时间和 5 秒比较，决定何时显示预警
  */
  _cookingProgressView->refresh(_stationSnapshotProvider, _burnWarningSeconds);
  // 放入、拿走或切配完成后，按后台工位状态更新砧板食材。
  if (_stationSnapshotProvider) { // 确认查询函数接入
    for (const auto &station : _layout.stations) {
      if (station.kind == "cutArea" || station.kind == "fryingPan" ||
          station.kind == "deepFryer" || station.kind == "beverageArea" ||
          station.kind == "beefCutArea" || station.kind == "wokArea" ||
          station.kind == "herbalTeaArea" ||
          (station.kind == "potArea" && station.itemRadius > 0)) {
        // 用工位 ID 查出物品，再同步贴图
        // snapshot ：工位在查询时的状态记录
        //  snapshot.item ：该工位当时存放的物品（画啥）
        const auto snapshot = _stationSnapshotProvider(station.id);
        _plateView.syncStationItem(station, snapshot.item);
        // station：画在何处
      }
    }
  }
}
