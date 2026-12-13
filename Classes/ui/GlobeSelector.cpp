#include "ui/GlobeSelector.h"

#include "2d/CCLight.h"
#include "3d/CCSprite3D.h"

#include <algorithm>
#include <cmath>

USING_NS_CC;

namespace {

    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kDragThreshold = 8.0f;
    constexpr float kMaximumPitch = 65.0f;

    const char* kFont = "Microsoft YaHei";

    const unsigned short kGlobeCameraMask =
        static_cast<unsigned short>(CameraFlag::USER1);

    const unsigned short kMarkerCameraMask =
        static_cast<unsigned short>(CameraFlag::USER2);

    // 这些编号与当前 defaultLevels() 的关卡顺序对应。
    const std::array<GlobeSelector::CountryInfo, 3> kCountries = { {
        {
            0,
            u8"日本",
            u8"★",
            "maps/japanese-kitchen-no-plates.png",
            36.0f,
            138.0f,
            true
        },
        {
            1,
            u8"美国",
            u8"★★",
            "maps/american-kitchen-no-plates.png",
            39.0f,
            -98.0f,
            false
        },
        {
            2,
            u8"中国",
            u8"★★★",
            "maps/chinese-kitchen-no-plates.png",
            35.0f,
            104.0f,
            false
        }
    } };

    float toRadians(float degrees) {
        return degrees * kPi / 180.0f;
    }

    float wrapDegrees(float degrees) {
        return std::remainder(degrees, 360.0f);
    }

} // 匿名命名空间

bool GlobeSelector::init() {
    if (!Node::init()) {
        return false;
    }

    const auto* director = Director::getInstance();
    const auto windowSize = director->getWinSize();
    const auto visibleSize = director->getVisibleSize();
    const auto origin = director->getVisibleOrigin();

    setAnchorPoint(Vec2::ZERO);
    setPosition(Vec2::ZERO);
    setContentSize(windowSize);

    _center = origin + Vec2(
        visibleSize.width * 0.32f,
        visibleSize.height * 0.50f
    );

    _radius = std::min(
        visibleSize.width * 0.215f,
        visibleSize.height * 0.32f
    );

    // 装饰使用默认相机，先于地球绘制。
    _halo = DrawNode::create();
    _shadow = DrawNode::create();

    addChild(_shadow, -2);
    addChild(_halo, -1);

    if (!createGlobe()) {
        return false;
    }

    createMarkers();
    registerInput();

    applyRotation();
    refreshDecoration();
    refreshMarkers(0.0f);

    scheduleUpdate();
    return true;
}

bool GlobeSelector::createGlobe() {
    auto* files = FileUtils::getInstance();

    if (!files->isFileExist("ui/globe.obj") ||
        !files->isFileExist("ui/world-map.png")) {
        CCLOG("地球选关资源缺失：请检查 ui/globe.obj 和 ui/world-map.png");
        return false;
    }

    const auto windowSize =
        Director::getInstance()->getWinSize();

    // 地球相机在默认界面之后绘制，避免被菜单背景盖住。
    _globeCamera = Camera::createOrthographic(
        windowSize.width,
        windowSize.height,
        1.0f,
        4000.0f
    );

    if (!_globeCamera) {
        return false;
    }

    _globeCamera->setCameraFlag(CameraFlag::USER1);
    _globeCamera->setDepth(1);
    _globeCamera->setPosition3D(Vec3(0.0f, 0.0f, 2000.0f));
    _globeCamera->lookAt(Vec3::ZERO);

    addChild(_globeCamera);

    // 图标相机最后绘制，使二维图标始终显示在球体上方。
    _markerCamera = Camera::createOrthographic(
        windowSize.width,
        windowSize.height,
        -1000.0f,
        1000.0f
    );

    if (!_markerCamera) {
        return false;
    }

    _markerCamera->setCameraFlag(CameraFlag::USER2);
    _markerCamera->setDepth(2);
    _markerCamera->setPosition3D(Vec3::ZERO);

    addChild(_markerCamera);

    // 分开控制上下倾斜和左右旋转，保证经纬度投影一致。
    _tiltNode = Node::create();
    _spinNode = Node::create();

    addChild(_tiltNode);
    _tiltNode->addChild(_spinNode);

    _globe = Sprite3D::create(
        "ui/globe.obj",
        "ui/world-map.png"
    );

    if (!_globe) {
        CCLOG("地球模型加载失败");
        return false;
    }

    // 保存的球体模型半径为一个模型单位。
    _globe->setScale(_radius);
    _globe->setLightMask(
        static_cast<unsigned int>(LightFlag::LIGHT1)
    );

    _spinNode->addChild(_globe);

    _tiltNode->setCameraMask(kGlobeCameraMask, true);

    // 只让这些灯光影响地球。
    auto* ambient = AmbientLight::create(
        Color3B(175, 175, 175)
    );

    auto* sunlight = DirectionLight::create(
        Vec3(0.5f, -0.8f, -1.0f),
        Color3B(85, 82, 76)
    );

    if (!ambient || !sunlight) {
        return false;
    }

    ambient->setLightFlag(LightFlag::LIGHT1);
    sunlight->setLightFlag(LightFlag::LIGHT1);

    addChild(ambient);
    addChild(sunlight);

    return true;
}

void GlobeSelector::createMarkers() {
    _markerLayer = Node::create();
    addChild(_markerLayer);

    const std::array<Color4F, 3> colors = { {
        Color4F(0.83f, 0.35f, 0.42f, 1.0f),
        Color4F(0.25f, 0.48f, 0.60f, 1.0f),
        Color4F(0.77f, 0.43f, 0.23f, 1.0f)
    } };

    for (std::size_t i = 0; i < kCountries.size(); ++i) {
        auto* marker = Node::create();

        auto* selectionHalo = DrawNode::create();
        selectionHalo->drawSolidCircle(
            Vec2::ZERO,
            41.0f,
            0.0f,
            48,
            Color4F(1.0f, 0.76f, 0.32f, 0.55f)
        );
        selectionHalo->setVisible(false);

        marker->addChild(selectionHalo, -1);

        auto* badge = DrawNode::create();

        badge->drawSolidCircle(
            Vec2(0.0f, -3.0f),
            34.0f,
            0.0f,
            48,
            Color4F(0.13f, 0.25f, 0.22f, 0.22f)
        );

        badge->drawSolidCircle(
            Vec2::ZERO,
            33.0f,
            0.0f,
            48,
            Color4F(1.0f, 0.98f, 0.91f, 1.0f)
        );

        badge->drawSolidCircle(
            Vec2::ZERO,
            28.0f,
            0.0f,
            48,
            colors[i]
        );

        marker->addChild(badge);

        auto* name = Label::createWithSystemFont(
            kCountries[i].name,
            kFont,
            21.0f
        );

        name->setColor(Color3B(255, 250, 235));
        name->setPosition(Vec2::ZERO);

        marker->addChild(name, 1);

        _markers[i] = marker;
        _markerHalos[i] = selectionHalo;

        _markerLayer->addChild(marker);
    }

    // 添加完子节点后统一设置，确保文字和底图使用同一台相机。
    _markerLayer->setCameraMask(kMarkerCameraMask, true);
}

void GlobeSelector::registerInput() {
    auto* mouse = EventListenerMouse::create();

    mouse->onMouseMove = [this](EventMouse* event) {
        if (!canReceiveInput() || _touchActive) {
            return;
        }

        changeHover(hitCountry(event->getLocation()));
        };

    _eventDispatcher->addEventListenerWithSceneGraphPriority(
        mouse, this
    );

    // 桌面端鼠标左键会进入这套触摸事件。
    auto* touch = EventListenerTouchOneByOne::create();
    touch->setSwallowTouches(true);

    touch->onTouchBegan = [this](Touch* touch, Event*) {
        if (!canReceiveInput() ||
            _touchActive ||
            _activationCooldown > 0.0f) {
            return false;
        }

        const Vec2 point = touch->getLocation();
        const int hit = hitCountry(point);

        // 地球和国家图标以外的点击交给其他界面处理。
        if (hit < 0 && !pointInsideGlobe(point)) {
            return false;
        }

        _touchActive = true;
        _focusing = false;
        _pressedLevel = hit;
        _dragDistance = 0.0f;
        _lastTouchPoint = point;

        changeHover(hit);
        return true;
        };

    touch->onTouchMoved = [this](Touch* touch, Event*) {
        if (!_touchActive || !canReceiveInput()) {
            return;
        }

        const Vec2 point = touch->getLocation();
        const Vec2 delta = point - _lastTouchPoint;

        _lastTouchPoint = point;
        _dragDistance += delta.length();

        // 少量抖动仍按点击处理。
        if (_dragDistance < kDragThreshold) {
            return;
        }

        changeHover(-1);

        _yaw = wrapDegrees(_yaw + delta.x * 0.30f);

        _pitch = clampf(
            _pitch - delta.y * 0.25f,
            -kMaximumPitch,
            kMaximumPitch
        );

        applyRotation();
        refreshMarkers(0.0f);
        };

    touch->onTouchEnded = [this](Touch* touch, Event*) {
        if (!_touchActive) {
            return;
        }

        _touchActive = false;

        const int pressedLevel = _pressedLevel;
        _pressedLevel = -1;

        // 已经发生拖动时，松开不能进入关卡。
        if (!canReceiveInput() ||
            _dragDistance >= kDragThreshold) {
            return;
        }

        const int releasedLevel =
            hitCountry(touch->getLocation());

        // 按下和松开都在同一个国家图标上才算点击。
        if (releasedLevel < 0 ||
            releasedLevel != pressedLevel) {
            return;
        }

        _selectedLevel = releasedLevel;
        _activationCooldown = 0.35f;

        changeHover(releasedLevel);

        auto callback = onChosen;
        if (callback) {
            callback(releasedLevel);
        }
        };

    touch->onTouchCancelled = [this](Touch*, Event*) {
        _touchActive = false;
        _pressedLevel = -1;
        _dragDistance = 0.0f;
        changeHover(-1);
        };

    _eventDispatcher->addEventListenerWithSceneGraphPriority(
        touch, this
    );
}

void GlobeSelector::update(float dt) {
    dt = clampf(dt, 0.0f, 0.05f);

    _activationCooldown = std::max(
        0.0f,
        _activationCooldown - dt
    );

    if (_focusing && !_touchActive) {
        const float blend = 1.0f - std::exp(-8.0f * dt);
        const float yawDifference =
            wrapDegrees(_targetYaw - _yaw);

        _yaw += yawDifference * blend;
        _pitch += (_targetPitch - _pitch) * blend;

        if (std::abs(yawDifference) < 0.05f &&
            std::abs(_targetPitch - _pitch) < 0.05f) {
            _yaw = _targetYaw;
            _pitch = _targetPitch;
            _focusing = false;
        }
    }

    _yaw = wrapDegrees(_yaw);

    applyRotation();
    refreshMarkers(dt);
}

void GlobeSelector::applyRotation() {
    if (!_tiltNode || !_spinNode) {
        return;
    }

    _tiltNode->setPosition3D(
        Vec3(_center.x, _center.y, 0.0f)
    );

    _tiltNode->setRotation3D(
        Vec3(_pitch, 0.0f, 0.0f)
    );

    _spinNode->setRotation3D(
        Vec3(0.0f, _yaw, 0.0f)
    );
}

void GlobeSelector::refreshDecoration() {
    if (!_halo || !_shadow) {
        return;
    }

    _halo->clear();
    _halo->setPosition(_center);

    _halo->drawSolidCircle(
        Vec2::ZERO,
        _radius + 13.0f,
        0.0f,
        96,
        Color4F(0.70f, 0.84f, 0.76f, 0.40f)
    );

    _shadow->clear();

    _shadow->setPosition(
        _center + Vec2(8.0f, -_radius - 19.0f)
    );

    _shadow->drawSolidCircle(
        Vec2::ZERO,
        _radius * 0.72f,
        0.0f,
        64,
        1.0f,
        0.13f,
        Color4F(0.14f, 0.25f, 0.21f, 0.16f)
    );
}

void GlobeSelector::refreshMarkers(float dt) {
    if (!_globe || !_globeCamera) {
        return;
    }

    _hoverElapsed += dt;

    // 包含球体缩放、左右旋转和上下倾斜。
    const Mat4 transform =
        _globe->getNodeToWorldTransform();

    Vec3 worldCenter;
    transform.transformPoint(Vec3::ZERO, &worldCenter);

    for (std::size_t i = 0; i < kCountries.size(); ++i) {
        const auto& country = kCountries[i];

        const Vec3 localPoint = pointOnSphere(
            country.latitude,
            country.longitude
        );

        Vec3 worldPoint;
        transform.transformPoint(localPoint, &worldPoint);

        Vec3 normal = worldPoint - worldCenter;
        normal.normalize();

        // 当前正交相机从正 Z 方向观察地球。
        const bool visible = normal.z > 0.12f;
        _markers[i]->setVisible(visible);

        if (!visible) {
            continue;
        }

        const Vec2 basePosition =
            _globeCamera->projectGL(worldPoint);

        const float baseScale =
            0.82f + normal.z * 0.18f;

        // 命中检测使用未跳动的位置。
        _markerBasePositions[i] = basePosition;
        _markerHitRadii[i] = 40.0f * baseScale;

        Vec2 displayPosition = basePosition;

        const bool hovered =
            country.levelIndex == _hoveredLevel;

        // 悬停时向上跳一次。
        if (hovered && _hoverElapsed < 0.28f) {
            const float progress = _hoverElapsed / 0.28f;
            displayPosition.y +=
                std::sin(progress * kPi) * 11.0f;
        }

        _markers[i]->setPosition(displayPosition);
        _markers[i]->setScale(
            baseScale * (hovered ? 1.10f : 1.0f)
        );

        _markerHalos[i]->setVisible(
            hovered ||
            country.levelIndex == _selectedLevel
        );
    }
}

Vec3 GlobeSelector::pointOnSphere(
    float latitude,
    float longitude
) {
    const float lat = toRadians(latitude);
    const float lon = toRadians(longitude);

    // 对应半径为一、北极朝正 Y 方向的球体。
    return Vec3(
        std::cos(lat) * std::sin(lon),
        std::sin(lat),
        std::cos(lat) * std::cos(lon)
    );
}

bool GlobeSelector::canReceiveInput() const {
    if (!_inputEnabled || !isRunning()) {
        return false;
    }

    // 父界面隐藏时，鼠标监听也应停止响应。
    for (const Node* node = this;
        node != nullptr;
        node = node->getParent()) {
        if (!node->isVisible()) {
            return false;
        }
    }

    return true;
}

bool GlobeSelector::pointInsideGlobe(
    const Vec2& point
) const {
    return point.distance(_center) <= _radius;
}

int GlobeSelector::hitCountry(
    const Vec2& point
) const {
    int result = -1;
    float nearestDistance = 1000000.0f;

    for (std::size_t i = 0; i < kCountries.size(); ++i) {
        if (!_markers[i] || !_markers[i]->isVisible()) {
            continue;
        }

        const float distance =
            point.distance(_markerBasePositions[i]);

        if (distance <= _markerHitRadii[i] &&
            distance < nearestDistance) {
            nearestDistance = distance;
            result = kCountries[i].levelIndex;
        }
    }

    return result;
}

void GlobeSelector::changeHover(int levelIndex) {
    if (_hoveredLevel == levelIndex) {
        return;
    }

    _hoveredLevel = levelIndex;
    _hoverElapsed = 0.0f;

    if (levelIndex >= 0) {
        _selectedLevel = levelIndex;
        notifyPreview(levelIndex);
    }
}

void GlobeSelector::notifyPreview(int levelIndex) {
    if (!getCountryInfo(levelIndex)) {
        return;
    }

    auto callback = onPreview;
    if (callback) {
        callback(levelIndex);
    }
}

void GlobeSelector::focusCountry(int levelIndex) {
    const auto* country = getCountryInfo(levelIndex);

    if (!country) {
        return;
    }

    _touchActive = false;
    _pressedLevel = -1;
    _hoveredLevel = -1;
    _selectedLevel = levelIndex;

    // 先用经度把国家转到中央，再用纬度调整上下倾斜。
    _targetYaw = -country->longitude;

    _targetPitch = clampf(
        country->latitude,
        -kMaximumPitch,
        kMaximumPitch
    );

    _focusing = true;

    notifyPreview(levelIndex);
}

void GlobeSelector::setGlobeCenter(
    const Vec2& center
) {
    _center = center;

    applyRotation();
    refreshDecoration();
    refreshMarkers(0.0f);
}

void GlobeSelector::setGlobeRadius(float radius) {
    _radius = clampf(radius, 80.0f, 500.0f);

    if (_globe) {
        _globe->setScale(_radius);
    }

    refreshDecoration();
    refreshMarkers(0.0f);
}

void GlobeSelector::setInputEnabled(bool enabled) {
    _inputEnabled = enabled;

    if (!enabled) {
        _touchActive = false;
        _pressedLevel = -1;
        _hoveredLevel = -1;
        _dragDistance = 0.0f;
    }
}

const GlobeSelector::CountryInfo*
GlobeSelector::getCountryInfo(int levelIndex) {
    for (const auto& country : kCountries) {
        if (country.levelIndex == levelIndex) {
            return &country;
        }
    }

    return nullptr;
}

void GlobeSelector::onExit() {
    _touchActive = false;
    _pressedLevel = -1;
    _hoveredLevel = -1;

    Node::onExit();
}