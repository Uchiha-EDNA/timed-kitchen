#ifndef KITCHEN_UI_PAUSE_LAYER_H
#define KITCHEN_UI_PAUSE_LAYER_H

#include "cocos2d.h"

class KitchenScene;   // 全局命名空间里的场景类（A 写的）

// 游戏内暂停层：右上角“暂停”按钮 + 半透明面板（继续 / 重新开始 / 返回菜单）
class PauseLayer : public cocos2d::Layer {
public:
    CREATE_FUNC(PauseLayer);
    bool init() override;

private:
    void showPausePanel();
    void hidePausePanel();
    void onResume();
    void onRestart();
    void onBackToMenu();
    KitchenScene* kitchenScene() const;

    cocos2d::Node* _panel = nullptr;
    cocos2d::EventListenerTouchOneByOne* _maskListener = nullptr;
    bool _paused = false;
};

#endif