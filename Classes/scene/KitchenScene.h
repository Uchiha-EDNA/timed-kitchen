#ifndef KITCHEN_SCENE_H
#define KITCHEN_SCENE_H

#include "cocos2d.h"
#include "world/KitchenLayout.h"
#include "common/KitchenContracts.h"
#include <functional>
#include <set>

class Player;

class KitchenScene : public cocos2d::Scene {
public:
  static cocos2d::Scene *createScene();
  bool init() override;
  void update(float dt) override;
  void setGameplayPaused(bool paused);
  void resetPlayer();
  void resetRoundView();
  void setStationInteractionHandler(kitchen::InteractionHandler handler);
  void setGameFrameProvider(kitchen::GameFrameProvider provider);
  const kitchen::KitchenLayout& layout() const { return _layout; }
  int selectedStation() const { return _selected; }   // C 用来告诉 B 玩家当前站哪个工位
  CREATE_FUNC(KitchenScene);

private:
  void onKeyPressed(cocos2d::EventKeyboard::KeyCode key);
  void refreshTarget();
  void refreshDebug();
  void interact(kitchen::InteractionAction action);
  kitchen::KitchenLayout _layout;
  Player *_player = nullptr;
  cocos2d::Node *_world = nullptr;
  cocos2d::DrawNode *_highlight = nullptr;
  cocos2d::DrawNode *_debug = nullptr;
  cocos2d::Label *_hint = nullptr;
  std::set<cocos2d::EventKeyboard::KeyCode> _keys;
  kitchen::InteractionHandler _interactionHandler;
  kitchen::GameFrameProvider _frameProvider;
  int _selected = -1;
  bool _debugVisible = false;
  bool _paused = false;
  bool _focused = true;
};
#endif
