#include "KitchenScene.h"
#include "player/Player.h"

USING_NS_CC;

namespace {
Vec2 vectorOf(kitchen::Point p) { return Vec2(p.x, p.y); }
kitchen::Point pointOf(Vec2 v) { return kitchen::Point(v.x, v.y); }
void outline(DrawNode *node, const kitchen::Box &box, const Color4F &color) {
  node->drawRect(Vec2(box.x, box.y),
                 Vec2(box.x + box.width, box.y + box.height), color);
}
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

bool KitchenScene::init() {
  if (!Scene::init())
    return false;
  const auto visible = Director::getInstance()->getVisibleSize();
  const auto origin = Director::getInstance()->getVisibleOrigin();
  const auto center = origin + Vec2(visible.width / 2, visible.height / 2);

  std::string error;
  const std::string json = FileUtils::getInstance()->getStringFromFile(
      "maps/japanese-kitchen-layout.json");
  auto background = Sprite::create("maps/japanese-kitchen-plates-v2.png");
  if (!_layout.parse(json, error) || !background) {
    const std::string message =
        !error.empty() ? error
                       : "Cannot load maps/japanese-kitchen-plates-v2.png";
    CCLOG("Kitchen initialization failed: %s", message.c_str());
    auto label = Label::createWithSystemFont(message, "Arial", 18);
    label->setPosition(center);
    label->setWidth(visible.width - 60);
    addChild(label);
    return true;
  }

  // One map-local coordinate system for artwork, collision and interaction.
  _world = Node::create();
  const float scaleX = visible.width / _layout.width;
  const float scaleY = visible.height / _layout.height;
  const float scale = scaleX < scaleY ? scaleX : scaleY;
  _world->setScale(scale);
  _world->setPosition(center -
                      Vec2(_layout.width, _layout.height) * (scale / 2));
  addChild(_world);
  background->setAnchorPoint(Vec2::ZERO);
  background->setScaleX(_layout.width / background->getContentSize().width);
  background->setScaleY(_layout.height / background->getContentSize().height);
  background->getTexture()->setAntiAliasTexParameters();
  _world->addChild(background);

  _highlight = DrawNode::create();
  _world->addChild(_highlight, 2);
  _player = Player::create();
  _world->addChild(_player, 5);
  _debug = DrawNode::create();
  _world->addChild(_debug, 10);

  auto bar = LayerColor::create(Color4B(20, 25, 31, 220), visible.width, 68);
  bar->setPosition(origin + Vec2(0, visible.height - 68));
  addChild(bar, 50);
  auto controls = Label::createWithSystemFont(
      u8"WASD：移动  E：拾取/放置  F：加工  F1：辅助线  R：角色归位",
      "Microsoft YaHei", 18);
  controls->setAnchorPoint(Vec2(0, 1));
  controls->setPosition(origin + Vec2(14, visible.height - 8));
  addChild(controls, 51);
  _hint = Label::createWithSystemFont("", "Microsoft YaHei", 18);
  _hint->setAnchorPoint(Vec2(0, 1));
  _hint->setPosition(origin + Vec2(14, visible.height - 38));
  addChild(_hint, 51);

  auto keyboard = EventListenerKeyboard::create();
  keyboard->onKeyPressed = [this](EventKeyboard::KeyCode key, Event *) {
    onKeyPressed(key);
  };
  keyboard->onKeyReleased = [this](EventKeyboard::KeyCode key, Event *) {
    _keys.erase(key);
  };
  _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32) ||                               \
    (CC_TARGET_PLATFORM == CC_PLATFORM_MAC) ||                                 \
    (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
  auto lostFocus = EventListenerCustom::create(
      GLViewImpl::EVENT_WINDOW_UNFOCUSED, [this](EventCustom *) {
        _focused = false;
        _keys.clear();
      });
  auto gotFocus = EventListenerCustom::create(GLViewImpl::EVENT_WINDOW_FOCUSED,
                                              [this](EventCustom *) {
                                                _focused = true;
                                                _keys.clear();
                                              });
  _eventDispatcher->addEventListenerWithSceneGraphPriority(lostFocus, this);
  _eventDispatcher->addEventListenerWithSceneGraphPriority(gotFocus, this);
#endif
  resetPlayer();
  scheduleUpdate();
  return true;
}

void KitchenScene::onKeyPressed(EventKeyboard::KeyCode key) {
  if (!_focused || _paused || !_player || !_keys.insert(key).second)
    return;
  using Key = EventKeyboard::KeyCode;
  if (key == Key::KEY_F1) {
    _debugVisible = !_debugVisible;
    refreshDebug();
  } else if (key == Key::KEY_R) {
    resetPlayer();
  } else if (key == Key::KEY_E) {
    interact(kitchen::InteractionAction::PickOrPlace);
  } else if (key == Key::KEY_F) {
    interact(kitchen::InteractionAction::Process);
  }
}

void KitchenScene::update(float dt) {
  if (!_player || _paused || !_focused)
    return;
  // C owns the simulation clock. The local dt is used only before C is wired.
  if (_frameProvider) {
    const auto frame = _frameProvider();
    if (frame.paused) {
      _keys.clear();
      return;
    }
    dt = static_cast<float>(frame.deltaSeconds);
  }
  using Key = EventKeyboard::KeyCode;
  auto down = [this](Key a, Key b) { return _keys.count(a) || _keys.count(b); };
  const Vec2 direction(
      static_cast<float>(down(Key::KEY_D, Key::KEY_RIGHT_ARROW)) -
          down(Key::KEY_A, Key::KEY_LEFT_ARROW),
      static_cast<float>(down(Key::KEY_W, Key::KEY_UP_ARROW)) -
          down(Key::KEY_S, Key::KEY_DOWN_ARROW));
  if (direction.lengthSquared() > 0) {
    _player->setFacing(direction);
    const auto next =
        _layout.move(pointOf(_player->getPosition()), pointOf(direction),
                     _layout.playerSpeed, dt, _layout.playerRadius);
    _player->setPosition(vectorOf(next));
    refreshTarget();
    refreshDebug();
  }
}

void KitchenScene::refreshTarget() {
  const int selected = _layout.findStation(pointOf(_player->getPosition()),
                                           pointOf(_player->getFacing()), 105);
  _highlight->clear();
  if (selected >= 0) {
    const auto &station = _layout.stations[selected];
    drawStationOutline(_highlight, station, Color4F(1, 0.85f, 0.10f, 1));
    _highlight->drawSolidCircle(vectorOf(station.interaction), 5, 0, 16,
                                Color4F(1, 0.85f, 0.10f, 1));
  }
  if (selected != _selected) {
    _selected = selected;
    _hint->setString(selected < 0
                         ? u8"走近工位并面向它，查看交互提示。"
                         : u8"已选中：" + _layout.stations[selected].label +
                               u8"  |  按 E / F 交互");
  }
}

void KitchenScene::refreshDebug() {
  _debug->clear();
  if (!_debugVisible)
    return;
  std::vector<Vec2> vertices;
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
  }
  _debug->drawCircle(_player->getPosition(), _layout.playerRadius, 0, 32, false,
                     Color4F(1, 1, 1, 1));
}

void KitchenScene::interact(kitchen::InteractionAction action) {
  refreshTarget();
  if (_selected < 0) {
    _hint->setString(u8"面前没有可交互的工位，请靠近并调整朝向。");
    return;
  }
  const auto &station = _layout.stations[_selected];
  CCLOG("Station interaction: %s (%s)", station.id.c_str(),
        station.kind.c_str());
  if (!_interactionHandler) {
    _hint->setString(u8"已定位「" + station.label +
                     u8"」；尚未接入 B 的加工系统。");
    return;
  }
  if (!_frameProvider) {
    _hint->setString(u8"尚未连接 C 的游戏时间，本次操作未执行。");
    return;
  }
  kitchen::InteractionRequest request;
  request.stationId = station.id;
  request.action = action;
  request.frame = _frameProvider();
  if (request.frame.paused) {
    _hint->setString(u8"游戏已暂停，本次操作未执行。");
    return;
  }
  const auto result = _interactionHandler(request, _player->heldItem());
  _hint->setString(result.message.empty()
                       ? (result.success ? u8"操作成功。" : u8"操作失败。")
                       : result.message);
}

void KitchenScene::resetPlayer() {
  if (!_player)
    return;
  _keys.clear();
  _player->setPosition(vectorOf(_layout.spawn));
  _player->setFacing(Vec2(0, 1));
  _selected = -2;
  refreshTarget();
  refreshDebug();
}

void KitchenScene::setGameplayPaused(bool paused) {
  _paused = paused;
  _keys.clear();
}

void KitchenScene::resetRoundView() {
  if (_player)
    _player->clearHeldItem();
  resetPlayer();
}

void KitchenScene::setStationInteractionHandler(
    kitchen::InteractionHandler handler) {
  _interactionHandler = std::move(handler);
}

void KitchenScene::setGameFrameProvider(kitchen::GameFrameProvider provider) {
  _frameProvider = std::move(provider);
}
