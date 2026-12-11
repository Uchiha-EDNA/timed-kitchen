#include "order/BackendHost.h"

#include "cooking/KitchenSystem.h"
#include "order/RoundController.h"
#include "scene/KitchenScene.h"

USING_NS_CC;

BackendHost *BackendHost::create(::KitchenScene *scene,
                                 kitchen::RoundController *controller) {
  auto *host = new BackendHost();
  if (host != nullptr && host->init(scene, controller)) {
    host->autorelease();
    return host;
  }
  delete host;
  return nullptr;
}

bool BackendHost::init(::KitchenScene *scene,
                       kitchen::RoundController *controller) {
  if (!Node::init()) {
    return false;
  }

  _scene = scene;
  _controller = controller;
  _system.reset(new kitchen::KitchenSystem());

  if (_scene != nullptr) {
    // 向场景提供当前共用的干净餐盘库存。
    _scene->setCleanPlateCountProvider(
        [this]() { return _system ? _system->cleanPlateCount() : 0; });
    // 向场景提供工位状态，供进度条和完成、烧焦图标读取。
    _scene->setStationSnapshotProvider(
        [this](const std::string &stationId) -> kitchen::StationSnapshot {
          if (!_system) {
            return kitchen::StationSnapshot{};
          }

          return _system->snapshot(stationId);
        },
        _system->settings().burnWarningSeconds);
    // 接入B的查询函数，读取该工位上实际存放的物品
    _scene->setStationItemProvider([this](const std::string &stationId) {
      return _system ? _system->snapshot(stationId).item : kitchen::Item{};
    });
    // 场景把操作者的请求和持物交给加工系统。
    _scene->setStationInteractionHandler(
        [this](const kitchen::InteractionRequest &request,
               kitchen::Item &heldItem) {
          if (!_system) {
            kitchen::ActionResult failure;
            failure.success = false;
            failure.failure = kitchen::Failure::BackendUnavailable;
            failure.message = "加工系统未就绪";
            return failure;
          }
          // 本次按键可能刚刷新工位，先同步两人的站位。
          update(0.0f);
          return _system->interact(request, heldItem);
        });
  }

  if (_controller != nullptr) {
    // 注册订单提交回调，同时保存后端指针给 update() 用。
    _controller->setBackend(_system.get());
  }

  // 必须比 RoundController(-100) 更早执行：
  // 本帧先告诉 B “玩家在哪个工位”，再让 RoundController 调 backend->update()。
  scheduleUpdateWithPriority(-200);
  return true;
}

void BackendHost::update(float dt) {
  if (_scene == nullptr || !_system) {
    return;
  }

  // 人工工位（砧板、水槽）只有在场时才累计加工进度。
  const auto &stations = _scene->layout().stations;
  const auto stationIdFor = [&](std::size_t playerIndex) -> std::string {
    const int index = _scene->selectedStation(playerIndex);
    if (index < 0 || index >= static_cast<int>(stations.size()))
      return {};
    return stations[index].id;
  };
  _system->setPlayerStations(stationIdFor(0), stationIdFor(1));
}