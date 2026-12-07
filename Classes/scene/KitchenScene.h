#ifndef KITCHEN_SCENE_H
#define KITCHEN_SCENE_H

#include "cocos2d.h"
#include "common/KitchenContracts.h"
#include "cooking/CookingProgressView.h"
#include "order/LevelConfig.h"
#include "scene/PlateStackView.h"
#include "world/KitchenLayout.h"
#include <array>
#include <functional>
#include <set>

class Player;

class KitchenScene : public cocos2d::Scene {
public:
  static cocos2d::Scene *createScene();
  static KitchenScene *createForStage(const kitchen::KitchenStage &stage);
  bool init() override;
  void update(float dt) override;
  void setGameplayPaused(bool paused);
  void resetPlayer();
  void resetRoundView();
  void setStationInteractionHandler(kitchen::InteractionHandler handler);
  void setGameFrameProvider(kitchen::GameFrameProvider provider);

  void setCleanPlateCountProvider(std::function<int()> provider);
  // 读取工位物品的接口
  using StationItemProvider = std::function<kitchen::Item(const std::string &)>;
  void setStationItemProvider(StationItemProvider provider);

  // 由后台提供工位状态查询函数，以及红条持续时间。
  void setStationSnapshotProvider(
      kitchen::CookingProgressView::SnapshotProvider provider,
      double burnWarningSeconds);

  const kitchen::KitchenLayout &layout() const { return _layout; }
  int selectedStation() const {
    return _selected;
  } // C 用来告诉 B 玩家当前站哪个工位
  CREATE_FUNC(KitchenScene);

private:
  bool initForStage(const kitchen::KitchenStage &stage);
  void onKeyPressed(cocos2d::EventKeyboard::KeyCode key);
  void refreshTarget();
  void refreshDebug();
  void interact(kitchen::InteractionAction action);

  // 刷新全部加工工位的进度和状态图标。
  void refreshCookingProgress();

  kitchen::CookingProgressView *_cookingProgressView = nullptr;
  kitchen::CookingProgressView::SnapshotProvider _stationSnapshotProvider;

  double _burnWarningSeconds = 5.0;

  PlateStackView _plateView;
  std::function<int()> _cleanPlateCountProvider;
  StationItemProvider _stationItemProvider;

  kitchen::KitchenLayout _layout;          // 当前地图数据
  Player *_player = nullptr;               // 玩家对象
  cocos2d::Node *_world = nullptr;         // 容纳地图、角色、选框的共同节点
  cocos2d::DrawNode *_highlight = nullptr; // 当前选中工位的黄色高亮
  cocos2d::DrawNode *_debug = nullptr;     // 调试辅助线
  cocos2d::Label *_hint = nullptr;         // 左上角动态提示
  std::set<cocos2d::EventKeyboard::KeyCode> _keys; // 当前正在按住的按键集合
  kitchen::InteractionHandler _interactionHandler; // B 提供的交互处理函数
  kitchen::GameFrameProvider _frameProvider;       // C 提供的时间读取函数
  int _selected = -1;                              // 当前选中工位的下标
  bool _debugVisible = false;                      // 是否显示辅助线
  bool _paused = false;                            // 场景是否暂停
  bool _focused = true;                            // 游戏窗口是否拥有焦点

  void refreshPlateView();
  void previewTakePlate(int stackIndex);

  // 演示模式下分别记录右上、右下两摞盘子的数量。
  std::array<int, 2> _previewPlateCounts{};
};
#endif
