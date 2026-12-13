#pragma once
#ifndef KITCHEN_UI_GLOBE_SELECTOR_H
#define KITCHEN_UI_GLOBE_SELECTOR_H

#include "cocos2d.h"

#include <array>
#include <functional>

// 组件和父节点保持原点，不进行整体缩放。
// 地球的位置和大小通过专门的接口调整。
class GlobeSelector : public cocos2d::Node {
public:
    struct CountryInfo {
        int levelIndex;
        const char* name;
        const char* difficulty;
        const char* previewImage;
        float latitude;
        float longitude;
        bool tutorial;
    };

    CREATE_FUNC(GlobeSelector);

    bool init() override;
    void update(float dt) override;
    void onExit() override;

    // 通知菜单更新国家预览。
    std::function<void(int)> onPreview;

    // 通知菜单进入对应关卡。
    std::function<void(int)> onChosen;

    void focusCountry(int levelIndex);
    void setGlobeCenter(const cocos2d::Vec2& center);
    void setGlobeRadius(float radius);
    void setInputEnabled(bool enabled);

    int getSelectedLevel() const {
        return _selectedLevel;
    }

    static const CountryInfo* getCountryInfo(int levelIndex);

private:
    bool createGlobe();
    void createMarkers();
    void registerInput();

    void applyRotation();
    void refreshDecoration();
    void refreshMarkers(float dt);

    bool canReceiveInput() const;
    bool pointInsideGlobe(const cocos2d::Vec2& point) const;
    int hitCountry(const cocos2d::Vec2& point) const;

    void changeHover(int levelIndex);
    void notifyPreview(int levelIndex);

    static cocos2d::Vec3 pointOnSphere(
        float latitude,
        float longitude
    );

    cocos2d::Camera* _globeCamera = nullptr;
    cocos2d::Camera* _markerCamera = nullptr;

    cocos2d::Node* _tiltNode = nullptr;
    cocos2d::Node* _spinNode = nullptr;
    cocos2d::Sprite3D* _globe = nullptr;

    cocos2d::Node* _markerLayer = nullptr;
    cocos2d::DrawNode* _halo = nullptr;
    cocos2d::DrawNode* _shadow = nullptr;

    std::array<cocos2d::Node*, 3> _markers{};
    std::array<cocos2d::DrawNode*, 3> _markerHalos{};

    // 命中范围不跟随悬停跳动，避免图标边缘反复触发。
    std::array<cocos2d::Vec2, 3> _markerBasePositions{};
    std::array<float, 3> _markerHitRadii{};

    cocos2d::Vec2 _center;
    cocos2d::Vec2 _lastTouchPoint;

    float _radius = 300.0f;
    float _yaw = -116.0f;
    float _pitch = 20.0f;

    float _targetYaw = -116.0f;
    float _targetPitch = 20.0f;

    float _dragDistance = 0.0f;
    float _hoverElapsed = 0.0f;
    float _activationCooldown = 0.0f;

    int _hoveredLevel = -1;
    int _pressedLevel = -1;
    int _selectedLevel = 0;

    bool _inputEnabled = true;
    bool _touchActive = false;
    bool _focusing = false;
};

#endif