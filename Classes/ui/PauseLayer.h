#ifndef KITCHEN_UI_PAUSE_LAYER_H
#define KITCHEN_UI_PAUSE_LAYER_H

#include "cocos2d.h"

class KitchenScene;
namespace kitchen {
    class RoundController;
}

class PauseLayer : public cocos2d::Layer {
public:
    CREATE_FUNC(PauseLayer);
    bool init() override;

    void bind(kitchen::RoundController* controller);

private:
    void showPausePanel();
    void hidePausePanel();
    void onResume();
    void onRestart();
    void onBackToMenu();
    KitchenScene* kitchenScene() const;

    kitchen::RoundController* _controller = nullptr;
    cocos2d::Node* _panel = nullptr;
    cocos2d::EventListenerTouchOneByOne* _maskListener = nullptr;
    bool _paused = false;
};

#endif