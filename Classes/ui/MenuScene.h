#pragma once
#ifndef KITCHEN_UI_MENU_SCENE_H
#define KITCHEN_UI_MENU_SCENE_H

#include "cocos2d.h"
#include "order/LevelConfig.h"

class MenuScene : public cocos2d::Layer {
public:
  static cocos2d::Scene *createScene();
  CREATE_FUNC(MenuScene);
  bool init() override;

private:
  void showStartPage();
  void showLevelPage();
  void clearPage();
  void enterLevel(int levelIndex);

  cocos2d::Node *_page = nullptr;
  kitchen::PlayMode _mode = kitchen::PlayMode::SinglePlayer;
};

#endif
