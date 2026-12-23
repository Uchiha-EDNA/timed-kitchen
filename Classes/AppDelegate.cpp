/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.

 http://www.cocos2d-x.org

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#include "AppDelegate.h"
// #include "scene/KitchenScene.h"
#include "ui/MenuScene.h"

// #define USE_AUDIO_ENGINE 1（音频启用的宏定义，若需要音频可以加）
// #define USE_SIMPLE_AUDIO_ENGINE 1

#if USE_AUDIO_ENGINE && USE_SIMPLE_AUDIO_ENGINE
#error                                                                         \
    "Don't use AudioEngine and SimpleAudioEngine at the same time. Please just select one in your game!"
#endif

#if USE_AUDIO_ENGINE
#include "audio/include/AudioEngine.h"
using namespace cocos2d::experimental;
#elif USE_SIMPLE_AUDIO_ENGINE
#include "audio/include/SimpleAudioEngine.h"
using namespace CocosDenshion;
#endif

USING_NS_CC;

static cocos2d::Size designResolutionSize =
    cocos2d::Size(1440, 960); // 游戏设计的分辨率（满足3:2）
// cocos-2dx默认的资源缩放参考数据
static cocos2d::Size smallResolutionSize =
    cocos2d::Size(480, 320); // 小尺寸资源缩放参考
static cocos2d::Size mediumResolutionSize =
    cocos2d::Size(1024, 768); // 中尺寸资源缩放参考
static cocos2d::Size largeResolutionSize =
    cocos2d::Size(2048, 1536); // 大尺寸资源缩放参考

AppDelegate::AppDelegate() {} // 构造函数，目前没有额外的初始化操作

AppDelegate::~AppDelegate() {
#if USE_AUDIO_ENGINE
  AudioEngine::end(); // 释放音频资源
#elif USE_SIMPLE_AUDIO_ENGINE
  SimpleAudioEngine::end();
#endif
}

void AppDelegate::
    initGLContextAttrs() { // 告诉cocos2dx配置图形窗口需要的OpenGL属性
  GLContextAttrs glContextAttrs = {
      8,  8, 8, 8,
      24, 8, 0}; // 红绿蓝透明，各8位；深度缓冲24位；模板缓冲8位，多采样数量0
  // 配置绘图的环境，代码算出位置，画到窗口里让玩家看见
  GLView::setGLContextAttrs(glContextAttrs);
}

static int register_all_packages() { // cocos模板的包注册函数，目前没啥用
  return 0;
}

bool AppDelegate::applicationDidFinishLaunching() {
  // 初始化
  auto director = Director::getInstance(); // 获取Director
  auto glview = director->getOpenGLView(); // 检查图形窗口是否已经存在
  if (!glview) { // 如果没有图形窗口，创建一个叫KitchenGame的窗口
#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32) ||                               \
    (CC_TARGET_PLATFORM == CC_PLATFORM_MAC) ||                                 \
    (CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
    // 根据当前电脑主显示器的实际分辨率创建全屏游戏窗口
    glview = GLViewImpl::createWithFullScreen("KitchenGame");
    // 如果全屏窗口创建失败，则尝试使用普通窗口
    if (!glview) {
      glview = GLViewImpl::createWithRect("KitchenGame",
                                          cocos2d::Rect(0, 0, 960, 640));
    }
#else
    glview = GLViewImpl::create("KitchenGame");
#endif
    // 两种窗口创建方式都失败时，终止游戏初始化
    if (!glview)
      return false;
    director->setOpenGLView(glview);
  }

  director->setDisplayStats(true);

  // 帧率设置为每秒60帧
  director->setAnimationInterval(1.0f / 60);

  glview->setDesignResolutionSize(designResolutionSize.width,
                                  designResolutionSize.height,
                                  ResolutionPolicy::SHOW_ALL); // 按比例填满画面
  auto frameSize = glview->getFrameSize();
  // 所有关卡和电脑使用统一的资源缩放比例
  // 保持原来1440×960窗口运行时的资源显示效果
  director->setContentScaleFactor(
      MIN(largeResolutionSize.height / designResolutionSize.height,
          largeResolutionSize.width / designResolutionSize.width));

  register_all_packages();

  // 创建一个KitchenScene
  // auto scene = KitchenScene::createScene();
  auto scene = MenuScene::createScene();

  // 运行厨房的场景
  director->runWithScene(scene);

  return true; // 返回true表示启动完成
}

// 在程序进入后台时执行
void AppDelegate::applicationDidEnterBackground() {
  Director::getInstance()->stopAnimation(); // 停止引擎动画的循环

#if USE_AUDIO_ENGINE
  AudioEngine::pauseAll(); // 如果启用了音频引擎，暂停
#elif USE_SIMPLE_AUDIO_ENGINE
  SimpleAudioEngine::getInstance()->pauseBackgroundMusic();
  SimpleAudioEngine::getInstance()->pauseAllEffects();
#endif
}

// 程序重新进入前台时执行
void AppDelegate::applicationWillEnterForeground() {
  Director::getInstance()->startAnimation(); // 恢复引擎动画循环

#if USE_AUDIO_ENGINE
  AudioEngine::resumeAll(); // 恢复音频
#elif USE_SIMPLE_AUDIO_ENGINE
  SimpleAudioEngine::getInstance()->resumeBackgroundMusic();
  SimpleAudioEngine::getInstance()->resumeAllEffects();
#endif
}
