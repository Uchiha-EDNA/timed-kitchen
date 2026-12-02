#include "Player.h"
#include <cmath>

USING_NS_CC;

namespace {

// 与上一版保持同样的可见高度，单位是厨房地图坐标。
constexpr float kChefVisibleHeight = 225.0f;
constexpr float kImageWidth = 1024.0f;
constexpr float kImageHeight = 1536.0f;

struct ViewSpec {
  const char *file;    // 相对于 Resources 的资源路径。
  float visibleTop;    // 原图从上向下计数的人物顶部位置。
  float visibleBottom; // 原图中的人物脚底位置。
  float footCenterX;   // 原图中鞋底范围的中心横坐标。
};

// 四张原图的透明留白不同，分别调整脚底锚点，并统一可见高度。
// 顺序与 Player.h 中的 FrontView、BackView、LeftView、RightView 一致。
const ViewSpec kViewSpecs[] = {
    {"characters/chef-front.png", 126.0f, 1420.0f, 501.5f},
    {"characters/chef-back.png", 125.0f, 1415.0f, 505.5f},
    {"characters/chef-left.png", 120.0f, 1420.0f, 466.0f},
    {"characters/chef-right.png", 128.0f, 1417.0f, 510.0f},
};

} // namespace

bool Player::init() {
  if (!Node::init()) {
    return false;
  }

  // 阴影和碰撞位置仍在脚底，不随图片方向和透明留白变化。
  auto shadow = DrawNode::create();
  shadow->drawSolidCircle(Vec2::ZERO, 20, 0, 32, 1.0f, 0.4f,
                          Color4F(0, 0, 0, 0.22f));
  addChild(shadow, 0);

  bool hasMissingImage = false;
  for (int index = 0; index < ViewCount; ++index) {
    const auto &spec = kViewSpecs[index];
    auto image = Sprite::create(spec.file);
    if (!image) {
      CCLOG("Cannot load chef image: %s", spec.file);
      hasMissingImage = true;
      continue;
    }

    // PNG 参数来自左上角坐标；引擎锚点使用左下角坐标的比例。
    image->setAnchorPoint(
        Vec2(spec.footCenterX / kImageWidth,
             (kImageHeight - spec.visibleBottom) / kImageHeight));
    image->setPosition(Vec2::ZERO);

    // 使用实际引擎尺寸计算缩放，兼容项目原有的内容缩放因子。
    const float visibleFraction =
        (spec.visibleBottom - spec.visibleTop) / kImageHeight;
    const float visibleHeight =
        image->getContentSize().height * visibleFraction;
    image->setScale(kChefVisibleHeight / visibleHeight);
    image->getTexture()->setAntiAliasTexParameters();
    image->setVisible(false);
    addChild(image, 1);
    _views[index] = image;
  }

  if (hasMissingImage) {
    // 图片缺失时提供可见提示，避免把空指针交给场景而导致崩溃。
    _missingView = Node::create();
    auto box = DrawNode::create();
    box->drawRect(Vec2(-45, 0), Vec2(45, kChefVisibleHeight),
                  Color4F(1, 0.2f, 0.2f, 1));
    _missingView->addChild(box);
    auto message = Label::createWithSystemFont(u8"缺少厨师方向图片",
                                               "Microsoft YaHei", 14);
    if (message) {
      message->setPosition(Vec2(0, kChefVisibleHeight / 2));
      _missingView->addChild(message);
    }
    _missingView->setVisible(false);
    addChild(_missingView, 1);
  }

  _arrow = DrawNode::create();
  addChild(_arrow, 2);
  setFacing(_facing);
  return true;
}

void Player::showView(ViewIndex index) {
  if (_currentView == static_cast<int>(index)) {
    return;
  }
  for (int i = 0; i < ViewCount; ++i) {
    if (_views[i]) {
      _views[i]->setVisible(i == static_cast<int>(index));
    }
  }
  if (_missingView) {
    _missingView->setVisible(_views[index] == nullptr);
  }
  _currentView = static_cast<int>(index);
}

void Player::setFacing(Vec2 direction) {
  if (direction.lengthSquared() < 0.001f) {
    return;
  }

  // 交互方向保持真实移动方向，图片选择不会修改碰撞或工位判断。
  _facing = direction.getNormalized();

  // 严格按用户约定：A 显示左侧图，D 显示右侧图。
  // 斜向移动时取绝对值较大的分量；两个分量相等时，横向图片优先。
  if (std::fabs(_facing.x) >= std::fabs(_facing.y)) {
    showView(_facing.x < 0 ? LeftView : RightView);
  } else {
    // S 的纵向分量小于零，显示正面；W 大于零，显示背面。
    showView(_facing.y < 0 ? FrontView : BackView);
  }

  if (!_arrow) {
    return;
  }
  _arrow->clear();
  const Vec2 side(-_facing.y, _facing.x);
  const Vec2 tip = _facing * 38;
  const Vec2 vertices[] = {tip, _facing * 25 + side * 7,
                           _facing * 25 - side * 7};
  _arrow->drawSolidPoly(vertices, 3, Color4F(1, 0.82f, 0.12f, 1));
}
