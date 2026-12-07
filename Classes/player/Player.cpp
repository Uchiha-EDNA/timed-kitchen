#include "Player.h"
#include <cmath>

USING_NS_CC;

namespace {

constexpr float kChefVisibleHeight = 225.0f; // 人物可见高度
constexpr float kImageWidth = 1024.0f;       // 人物原图宽度
constexpr float kImageHeight = 1536.0f;      // 人物原图高度

// 一张人物图的显示参数
struct ViewSpec {
  const char *file;    // 相对于 Resources 的图片资源路径。
  float visibleTop;    // 原图从上向下计数的人物顶部位置。
  float visibleBottom; // 原图中的人物脚底位置。
  float footCenterX;   // 原图中鞋底范围的中心横坐标。
  Vec2 heldItemOffset; // 持物位置相对于角色脚底的偏移。
  int heldItemZ;       // 持物在角色内部的绘制层级。
}; // 用于处理四张PNG不同的透明留白

// 四张原图的透明留白不同，分别调整脚底锚点，并统一可见高度。
// 正面、背面、左侧、右侧四张图片的参数表
const ViewSpec kViewSpecs[] = {
    {"characters/chef-front.png", 126.0f, 1420.0f, 501.5f, Vec2(0, 79), 3},
    {"characters/chef-back.png", 125.0f, 1415.0f, 505.5f, Vec2(55, 82), 0},
    {"characters/chef-left.png", 120.0f, 1420.0f, 466.0f, Vec2(-41, 76), 3},
    {"characters/chef-right.png", 128.0f, 1417.0f, 510.0f, Vec2(44, 76), 3},
}; // 人物图片的层级是 1，背面用 0 让身体挡住一部分盘子，其他方向用 3
   // 把盘子画在人物前面

} // namespace

bool Player::init() {
  if (!Node::init()) { // 初始化基类Node
    return false;
  }

  // 阴影和碰撞位置仍在脚底，不随图片方向和透明留白变化。
  auto shadow = DrawNode::create();
  shadow->drawSolidCircle(Vec2::ZERO, 20, 0, 32, 1.0f, 0.4f,
                          Color4F(0, 0, 0, 0.22f));
  addChild(shadow, 0); // 在脚底创建椭圆阴影

  bool hasMissingImage = false;
  for (int index = 0; index < ViewCount; ++index) { // 遍历四张图的配置
    const auto &spec = kViewSpecs[index];
    auto image = Sprite::create(spec.file); // 加载图片
    if (!image) {
      CCLOG("无法加载厨师形象：%s", spec.file);
      hasMissingImage = true;
      continue;
    }

    // PNG 参数来自左上角坐标；引擎锚点使用左下角坐标的比例
    // 根据各图鞋底的位置设置锚点
    image->setAnchorPoint(
        Vec2(spec.footCenterX / kImageWidth,
             (kImageHeight - spec.visibleBottom) / kImageHeight));
    image->setPosition(Vec2::ZERO);
    // 扣除透明留白比例，统一人物可见高度
    const float visibleFraction =
        (spec.visibleBottom - spec.visibleTop) / kImageHeight;
    const float visibleHeight =
        image->getContentSize().height * visibleFraction;
    image->setScale(kChefVisibleHeight / visibleHeight);
    image->getTexture()->setAntiAliasTexParameters(); // 把四张图加入玩家节点
    image->setVisible(false);                         // 先隐藏图片
    addChild(image, 1);
    _views[index] = image;
  }
  // 如果有资源缺失，创建红框和“缺少厨师方向图片”提示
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

  _arrow = DrawNode::create(); // 创建黄色箭头
  addChild(_arrow, 2);
  _heldItemAnchor = Node::create();
  addChild(_heldItemAnchor, 3);
  setFacing(_facing); // 按初始朝向显示对应图片
  return true;
  // 图片只在初始化时加载，移动时只是切换可见状态，不会每一帧重新读取PNG
}
// 负责真正切换图片
void Player::showView(ViewIndex index) {
  if (_currentView ==
      static_cast<int>(index)) { // 如果请求的方向与当前方向一致，直接返回
    return;
  }
  for (int i = 0; i < ViewCount; ++i) {
    if (_views[i]) {
      _views[i]->setVisible(i == static_cast<int>(index)); // 显示指定方向的图片
    }
    // 隐藏其余图片
  }
  if (_missingView) {
    _missingView->setVisible(_views[index] ==
                             nullptr); // 如果指定图片缺失，显示缺图提示
  }
  const auto &spec = kViewSpecs[index];
  _heldItemAnchor->setPosition(spec.heldItemOffset);
  _heldItemAnchor->setLocalZOrder(spec.heldItemZ);
  _currentView = static_cast<int>(index); // 更新 _currentView
}

// 根据传入方向更新参数
void Player::setFacing(Vec2 direction) {
  if (direction.lengthSquared() < 0.001f) {
    return;
  }

  // 交互方向保持真实移动方向，图片选择不会修改碰撞或工位判断。
  _facing = direction.getNormalized();

  // 斜向移动时取绝对值较大的分量；两个分量相等时，横向图片优先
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
