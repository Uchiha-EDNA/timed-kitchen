#include "cooking/KitchenSystem.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace kitchen {
namespace {
// 构造失败结果，普通交互失败通过返回值反馈给 A
ActionResult makeFailure(Failure failure, const std::string &message) {
  ActionResult result;
  result.success = false;
  result.failure = failure;
  result.message = message;
  return result;
}

// 判断seconds是否为合法的加工时长（数值有限，大于零）
bool validDuration(double seconds) {
  return std::isfinite(seconds) && seconds > 0.0;
}

// 只检查时间数据的基本合法性
bool validFrame(const GameFrame &frame) {
  return std::isfinite(frame.elapsedSeconds) &&
         std::isfinite(frame.deltaSeconds) && frame.elapsedSeconds >= 0.0 &&
         frame.deltaSeconds >= 0.0 &&
         (!frame.paused || frame.deltaSeconds == 0.0);
}

// 自动维护“正在交互”标记
class InteractionGuard {
public:
  explicit InteractionGuard(bool &flag) : flag_(flag) { flag_ = true; }

  ~InteractionGuard() { flag_ = false; }

  InteractionGuard(const InteractionGuard &) = delete;
  InteractionGuard &operator=(const InteractionGuard &) = delete;

private:
  bool &flag_;
};
} // namespace

//==================== 创建加工系统 ========================
KitchenSystem::KitchenSystem(const CookingSettings &settings)
    : settings_(settings) {
  // 检查全部时长，防止无效数值造成错误进度或无法完成加工
  if (!validDuration(settings_.cutSeconds) ||
      !validDuration(settings_.cookSeconds) ||
      !validDuration(settings_.washSeconds) ||
      !validDuration(settings_.burnDelaySeconds) ||
      !validDuration(settings_.burnWarningSeconds) ||
      !validDuration(settings_.panCookSeconds) ||
      !validDuration(settings_.deepFrySeconds) ||
      !validDuration(settings_.beverageFillSeconds) ||
      !validDuration(settings_.beefCutSeconds) ||
      !validDuration(settings_.wokCookSeconds) ||
      !validDuration(settings_.herbalTeaFillSeconds)) {
    throw std::invalid_argument(
        u8"所有加工时间、烧焦等待时间和红条持续时间都必须是有限正数");
  }

  // 红条属于做熟后的等待阶段，不能长于整个烧焦等待时间
  if (settings_.burnWarningSeconds > settings_.burnDelaySeconds) {
    throw std::invalid_argument(
        u8"红色警示时间不能超过做熟后到烧焦的总等待时间");
  }
}

//==================== E、F 交互 ===============================
ActionResult KitchenSystem::interact(const InteractionRequest &request,
                                     Item &heldItem) {
  if (!initialized_) {
    return makeFailure(Failure::BackendUnavailable, "加工系统尚未初始化");
  }

  // C的订单回调不能再次进入B的交互入口
  if (interacting_) {
    return makeFailure(Failure::Busy, "正在处理交互，请勿重复进入加工系统");
  }

  if (request.frame.roundId != currentFrame_.roundId) {
    return makeFailure(Failure::WrongRound, "该操作不属于当前关卡");
  }

  if (request.frame.paused || currentFrame_.paused) {
    return makeFailure(Failure::Paused, "游戏已暂停");
  }

  if (!validFrame(request.frame)) {
    return makeFailure(Failure::NotReady, "交互请求中的游戏时间无效");
  }

  // 这里只校验快照；同一帧仍允许执行多次独立的 E、F 操作
  if (request.frame.tick != currentFrame_.tick ||
      request.frame.elapsedSeconds != currentFrame_.elapsedSeconds) {
    return makeFailure(Failure::NotReady, "游戏时间未同步，请先更新加工系统");
  }

  const auto found = stations_.find(request.stationId);

  if (found == stations_.end()) {
    return makeFailure(Failure::UnknownStation,
                       "找不到工位：" + request.stationId);
  }

  CookingStation &station = *found->second;
  InteractionGuard guard(interacting_);

  switch (request.action) {
  case InteractionAction::PickOrPlace: {
    // 先使用持物副本执行操作，成功后才写回玩家真正的持物
    // 工位内部也必须保证返回失败时不修改自身状态或库存
    Item candidate = heldItem;

    ActionResult result = station.pickOrPlace(candidate);

    if (result.success) {
      heldItem = std::move(candidate);
    }

    return result;
  }

  case InteractionAction::Process:
    // F只启动加工；进度推进统一交给update
    return station.startProcess(currentFrame_);

  default:
    return makeFailure(Failure::WrongItem, "未知的交互操作");
  }
}

//==================== 更新全部工位 ==============================
void KitchenSystem::update(const GameFrame &frame) {
  if (!initialized_ || interacting_) {
    return;
  }

  // 重开或切换地图后，忽略上一局遗留的更新
  if (frame.roundId != currentFrame_.roundId) {
    return;
  }

  if (!validFrame(frame)) {
    return;
  }

  // 不接受过期编号，也不允许累计游戏时间倒退
  if (frame.tick < currentFrame_.tick ||
      frame.elapsedSeconds < currentFrame_.elapsedSeconds) {
    return;
  }

  // 暂停期间，累计游戏时间必须保持不变
  if (frame.paused && frame.elapsedSeconds != currentFrame_.elapsedSeconds) {
    return;
  }

  if (frame.tick == currentFrame_.tick) {
    // 相同 tick 只允许同步暂停状态，不再次推进工位
    // 累计时间不同，说明不是同一份有效快照
    if (frame.elapsedSeconds == currentFrame_.elapsedSeconds) {
      currentFrame_ = frame;
    }
    return;
  }

  currentFrame_ = frame;

  if (frame.paused) {
    return;
  }

  // 切菜和洗盘由工位检查玩家是否在场
  // 煮锅、煎锅、炸锅和饮料机启动后可以独立推进
  for (auto &entry : stations_) {
    entry.second->update(frame);
  }
}

//==================== 查询工位和菜品 =======================
StationSnapshot KitchenSystem::snapshot(const std::string &stationId) const {
  const auto found = stations_.find(stationId);

  // 当前接口没有查询错误字段，因此未知工位返回空快照。
  // 对未知工位执行交互时，会返回 UnknownStation。
  if (found == stations_.end()) {
    return StationSnapshot{};
  }

  return found->second->snapshot();
}

int KitchenSystem::cleanPlateCount() const {
    int total = 0;
    for (const auto& entry : stations_) {
        const auto state = entry.second->snapshot();
        if (state.item.kind == ItemKind::Plate &&
            !state.item.dirtyPlate && state.item.contents.empty()) {
            total += state.plateCount();
        }
    }
    return total;
}

DishResult KitchenSystem::inspectDish(const Item &item) const {
  // 统一交给菜谱系统识别：餐盘检查食材组合，杯子检查饮料
  // 本函数只查询，不消耗物品、不修改工位，也不调用订单提交回调
  return recipes_.inspect(item);
}

//==================== 初始化与重新开始 ======================
void KitchenSystem::reset(const std::vector<StationDefinition>& definitions,
    const GameFrame& frame) {
    if (interacting_) {
        throw std::logic_error("不能在交互或订单回调中重置加工系统");
    }
    if (!validFrame(frame) || frame.elapsedSeconds != 0.0 ||
        frame.deltaSeconds != 0.0) {
        throw std::invalid_argument("初始化或重开时，累计时间和本帧时间必须为零");
    }
    if (initialized_ && frame.roundId == currentFrame_.roundId) {
        throw std::invalid_argument("重开或切换地图时必须使用新的 roundId");
    }

    // 六只盘子初始放在两个普通台面上，防止配置错误增加或减少盘子。
    int total = 0;
    int initialStacks = 0;
    for (const auto& definition : definitions) {
        const int count = definition.initialPlateCount;
        if (count < 0 || count > kTotalPlateCount ||
            (count > 0 && definition.kind != StationKind::emptyArea)) {
            throw std::invalid_argument("初始盘堆配置无效：" + definition.id);
        }
        if (count > kTotalPlateCount - total) {
            throw std::invalid_argument("初始盘子总数超过六只");
        }
        total += count;
        if (count > 0) {
            ++initialStacks;
        }
    }
    if (total != kTotalPlateCount || initialStacks != 2) {
        throw std::invalid_argument("请在两个普通台面上配置总共六只初始干净盘");
    }

    // 先完整创建新工位，全部成功后才替换上一局状态。
    StationMap rebuilt;
    rebuilt.reserve(definitions.size());
    for (const auto& definition : definitions) {
        if (definition.id.empty() ||
            rebuilt.find(definition.id) != rebuilt.end()) {
            throw std::invalid_argument("工位编号为空或重复：" + definition.id);
        }
        auto station = makeStation(definition, recipes_, submitHandler_,
            definition.initialPlateCount, settings_);
        if (!station) {
            throw std::invalid_argument("工位配置无效：" + definition.id);
        }
        station->reset();
        rebuilt.emplace(definition.id, std::move(station));
    }

    stations_.swap(rebuilt);
    currentFrame_ = frame;
    initialized_ = true;
    // 玩家持物由场景清空，订单、分数和计时由流程控制器重置。
}

//==================== 注册订单提交回调 =======================
void KitchenSystem::setSubmitDishHandler(SubmitDishHandler handler) {
  if (interacting_) {
    throw std::logic_error("不能在执行订单回调时替换订单提交函数");
  }

  // ServingStation 持有这个成员的引用
  // 更新回调内容后，已经创建的出餐口也会使用新回调
  submitHandler_ = std::move(handler);
}

//==================== 更新玩家在场信息 =======================
void KitchenSystem::setPlayerStation(const std::string &stationId) {
  setPlayerStations(stationId, {});
}

void KitchenSystem::setPlayerStations(const std::string &first,
                                      const std::string &second) {
  if (interacting_) {
    return;
  }

  // 两人同时靠近不同工位时，各工位独立保留在场标记。
  for (auto &entry : stations_) {
    entry.second->setPlayerPresent((!first.empty() && entry.first == first) ||
                                   (!second.empty() && entry.first == second));
  }
}

} // namespace kitchen
