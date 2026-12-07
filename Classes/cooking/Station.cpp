#include "cooking/Station.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kitchen {
namespace {

// 统一构造操作结果，避免各工位遗漏失败原因
ActionResult makeResult(bool success, Failure failure,
                        const std::string &message) {
  ActionResult result;
  result.success = success;
  result.failure = failure;
  result.message = message;
  return result;
}

// 操作成功，并返回相应的操作成功提示信息
ActionResult succeed(const std::string &message) {
  return makeResult(true, Failure::None, message);
}

// 操作失败，并返回相应的失败情况和提示信息
ActionResult fail(Failure failure, const std::string &message) {
  return makeResult(false, failure, message);
}

// 判断seconds是否为合法的加工时长（数值有限，大于零）
bool validDuration(double seconds) {
  return std::isfinite(seconds) && seconds > 0.0;
}

// 判断这一帧的游戏时间数据是否基本合法
bool validFrame(const GameFrame &frame) {
  return std::isfinite(frame.elapsedSeconds) &&
         std::isfinite(frame.deltaSeconds) && frame.elapsedSeconds >= 0.0 &&
         frame.deltaSeconds >= 0.0 &&
         (!frame.paused || frame.deltaSeconds == 0.0);
}

// 判断食物是否烧焦
bool isBurntIngredient(const Item &item) {
  return item.kind == ItemKind::Ingredient &&
         item.ingredient.state == IngredientState::Burnt;
}

// 判断饭是否熟了
bool isRawRice(const Item &item) {
  return item.kind == ItemKind::Ingredient &&
         item.ingredient.id == IngredientId::Rice &&
         item.ingredient.state == IngredientState::Raw;
}

IngredientId sourceIngredientFor(StationKind kind) {
  switch (kind) {
  case StationKind::salmonArea:
    return IngredientId::Salmon;
  case StationKind::riceArea:
    return IngredientId::Rice;
  case StationKind::beefArea:
    return IngredientId::Beef;
  case StationKind::chickenArea:
    return IngredientId::Chicken;
  case StationKind::breadArea:
    return IngredientId::Bread;
  default:
    return IngredientId::None;
  }
}

const char *sourcePickupMessage(IngredientId id) {
  switch (id) {
  case IngredientId::Salmon:
    return "已取得一份生三文鱼";
  case IngredientId::Rice:
    return "已取得一份生米";
  case IngredientId::Beef:
    return "已取得一份生牛肉";
  case IngredientId::Chicken:
    return "已取得一份生鸡肉";
  case IngredientId::Bread:
    return "已取得一份面包胚";
  default:
    return nullptr;
  }
}

// 规则待确认的工位仍走现有交互入口，并提供明确的失败反馈。
class PendingStation final : public CookingStation {
public:
  using CookingStation::CookingStation;

  ActionResult pickOrPlace(Item &) override {
    return fail(Failure::NotReady, "该工位的操作规则待接入");
  }
  ActionResult startProcess(const GameFrame &) override {
    return fail(Failure::NotReady, "该工位的操作规则待接入");
  }
};

} // namespace

//==================== 普通工位的默认F键行为 ====================
ActionResult CookingStation::startProcess(const GameFrame &frame) {
  if (frame.paused) {
    return fail(Failure::Paused, "游戏已暂停");
  }

  return fail(Failure::WrongItem, "这个工位不支持加工，请使用 E 交互");
}

//==================== 食材供应点(取食材) ===================================
ActionResult IngredientSourceStation::pickOrPlace(Item &heldItem) {
  if (heldItem.kind != ItemKind::Empty) {
    return fail(Failure::HandsFull, "手里已有物品，请先放下");
  }

  const char *message = sourcePickupMessage(ingredient_);
  if (!message) {
    return fail(Failure::WrongItem, "取料口没有配置有效食材");
  }

  Item food;
  food.kind = ItemKind::Ingredient;
  food.ingredient.id = ingredient_;
  food.ingredient.state = IngredientState::Raw;

  heldItem = std::move(food);

  return succeed(message);
}

//==================== 餐盘供应点(归还或者取出一个盘子)
//================================
ActionResult PlateSourceStation::pickOrPlace(Item &heldItem) {
  if (cleanPlateCount_ < 0 || cleanPlateCount_ > kTotalPlateCount) {
    return fail(Failure::BackendUnavailable, "餐盘库存状态异常");
  }

  // 空手时，从两个取盘口共用的库存中领取一个盘子
  if (heldItem.kind == ItemKind::Empty) {
    if (cleanPlateCount_ == 0) {
      return fail(Failure::NotReady, "没有干净餐盘，请先回收并清洗");
    }

    Item plate;
    plate.kind = ItemKind::Plate;
    plate.dirtyPlate = false;

    heldItem = std::move(plate);
    --cleanPlateCount_;

    return succeed("已取得一个干净餐盘");
  }

  // 干净空盘可以归还任一取盘口，重新进入共用库存
  if (heldItem.kind != ItemKind::Plate) {
    return fail(Failure::WrongItem, "这里只能领取或归还餐盘");
  }

  if (heldItem.dirtyPlate) {
    return fail(Failure::WrongItem, "脏盘需要先到水槽清洗");
  }

  if (!heldItem.contents.empty()) {
    return fail(Failure::WrongItem, "请先交付或清空盘内食物，再归还餐盘");
  }

  if (cleanPlateCount_ >= kTotalPlateCount) {
    return fail(Failure::Occupied, "餐盘库存已满");
  }

  ++cleanPlateCount_;
  heldItem = Item{};

  return succeed("已归还干净餐盘");
}

//==================== 普通台面与装盘 ========================
ActionResult CounterStation::pickOrPlace(Item &heldItem) {
  // 烧焦食材只能带去垃圾桶，不能放回普通台面
  if (isBurntIngredient(heldItem)) {
    return fail(Failure::WrongItem, "烧焦食材只能丢入垃圾桶");
  }

  // 桌面上为空时
  if (state_.item.kind == ItemKind::Empty) {
    if (heldItem.kind == ItemKind::Empty) {
      return fail(Failure::EmptyHand, "台面为空，手里也没有物品");
    }

    if (heldItem.kind != ItemKind::Ingredient &&
        heldItem.kind != ItemKind::Plate) {
      return fail(Failure::WrongItem, "该物品不能放在台面上");
    }

    state_.item = std::move(heldItem);
    heldItem = Item{};

    return succeed("已将物品放到台面");
  }

  if (heldItem.kind == ItemKind::Empty) {
    heldItem = std::move(state_.item);
    state_ = StationSnapshot{};

    return succeed("已取走台面上的物品");
  }

  // 台面已有餐盘、玩家拿着食材时，尝试把食材加入餐盘
  if (state_.item.kind == ItemKind::Plate &&
      heldItem.kind == ItemKind::Ingredient) {
    // 判断玩家手里的食材，能不能加入台面上的餐盘
    const ActionResult checked =
        recipes_.canAddToPlate(state_.item, heldItem.ingredient);

    if (!checked.success) {
      return checked;
    }

    state_.item.contents.push_back(heldItem.ingredient);
    heldItem = Item{};

    return succeed("食材已加入餐盘");
  }

  return fail(Failure::Occupied, "台面已被占用，请先取走原物品");
}

//==================== 垃圾桶 ========================
ActionResult BinStation::pickOrPlace(Item &heldItem) {
  if (heldItem.kind == ItemKind::Empty) {
    return fail(Failure::EmptyHand, "手里没有可丢弃的物品");
  }

  if (heldItem.kind == ItemKind::Plate) {
    if (heldItem.contents.empty()) {
      return fail(Failure::NotReady, "餐盘已经为空");
    }

    // 只丢弃食物，保留餐盘，也保留原来的清洁状态。
    heldItem.contents.clear();

    return succeed(heldItem.dirtyPlate ? "已清空食物，餐盘仍需清洗"
                                       : "已清空盘内食物");
  }

  if (heldItem.kind != ItemKind::Ingredient) {
    return fail(Failure::WrongItem, "该物品不能丢弃");
  }

  heldItem = Item{};
  return succeed("已丢弃食材");
}

// ==================== 人工加工：切菜和洗盘 ========================
ActionResult ManualStation::pickOrPlace(Item &heldItem) {
  if (state_.item.kind == ItemKind::Empty) {
    if (heldItem.kind == ItemKind::Empty) {
      return fail(Failure::EmptyHand, "请先拿取需要加工的物品");
    }

    const ActionResult checked = validateInput(heldItem);

    if (!checked.success) {
      return checked;
    }

    // 清除上一份物品的加工记录，但保留当前玩家在场信息
    const bool present = playerPresent_;
    ManualStation::reset();
    playerPresent_ = present;

    state_.item = std::move(heldItem);
    heldItem = Item{};

    return succeed("已放入物品，按 F 开始加工");
  }

  if (heldItem.kind != ItemKind::Empty) {
    return fail(Failure::HandsFull, "请先空出双手，再取走工位上的物品");
  }

  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::NotReady, "加工尚未完成，请等待进度条结束");
  }

  // 尚未按 F 时可以取回原物品；加工完成后可以取走成品。
  heldItem = std::move(state_.item);

  const bool present = playerPresent_;
  ManualStation::reset();
  playerPresent_ = present;

  return succeed("已取走工位上的物品");
}

// 加工
ActionResult ManualStation::startProcess(const GameFrame &frame) {
  if (frame.paused) {
    return fail(Failure::Paused, "游戏已暂停");
  }

  if (!validFrame(frame)) {
    return fail(Failure::NotReady, "游戏时间无效");
  }

  if (!validDuration(duration_)) {
    return fail(Failure::BackendUnavailable, "加工时长配置无效");
  }

  if (state_.item.kind == ItemKind::Empty) {
    return fail(Failure::EmptyHand, "请先按 E 放入物品");
  }

  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::Busy, "加工已经启动，不会重置已有进度");
  }

  if (state_.phase == ProcessingPhase::Ready) {
    return fail(Failure::NotReady, "加工已经完成，请按 E 取走");
  }

  const ActionResult checked = validateInput(state_.item);

  if (!checked.success) {
    return checked;
  }

  if (!playerPresent_) {
    return fail(Failure::NotReady, "请站在对应工位的加工范围内");
  }

  workedSeconds_ = 0.0;
  lastTime_ = frame.elapsedSeconds;
  roundId_ = frame.roundId;
  lastTick_ = frame.tick;

  state_.phase = ProcessingPhase::Processing;
  state_.progress = 0.0f;
  state_.secondsUntilBurnt = 0.0;

  return succeed("加工已启动，离开范围会暂停进度");
}

// 更新人工加工进度
void ManualStation::update(const GameFrame &frame) {
  if (state_.phase != ProcessingPhase::Processing) {
    return;
  }

  if (!validFrame(frame) || frame.roundId != roundId_ ||
      frame.tick <= lastTick_ || frame.elapsedSeconds < lastTime_) {
    return;
  }

  if (frame.paused && frame.elapsedSeconds != lastTime_) {
    return;
  }

  // 算出距离上次更新经过了多少游戏时间
  const double elapsed = frame.elapsedSeconds - lastTime_;

  // 即使玩家离开，也更新基准时间
  // 否则返回工位时，离开期间的时间会被错误补算
  lastTime_ = frame.elapsedSeconds;
  lastTick_ = frame.tick;

  if (frame.paused || !playerPresent_) {
    return;
  }

  // 人工加工只累计本帧有效时间，不补算漏掉的历史时间
  const double step = (std::min)(frame.deltaSeconds, elapsed);

  workedSeconds_ = (std::min)(duration_, workedSeconds_ + step);

  // 加工了多少比率
  state_.progress = static_cast<float>(workedSeconds_ / duration_);

  // 小容差避免浮点累计误差导致进度接近满值却迟迟不完成
  if (duration_ - workedSeconds_ <= 1e-9) {
    finishWork(state_.item);

    workedSeconds_ = duration_;
    state_.phase = ProcessingPhase::Ready;
    state_.progress = 1.0f;
  }
}

void ManualStation::reset() {
  CookingStation::reset();

  workedSeconds_ = 0.0;
  lastTime_ = 0.0;
  roundId_ = 0;
  lastTick_ = 0;
}

//==================== 砧板 =======================================
ActionResult CutStation::validateInput(const Item &item) const {
  if (item.kind != ItemKind::Ingredient ||
      item.ingredient.id != IngredientId::Salmon ||
      item.ingredient.state != IngredientState::Raw) {
    return fail(Failure::WrongItem, "砧板只接受未切的生三文鱼");
  }

  return succeed("可以切配");
}

void CutStation::finishWork(Item &item) {
  item.ingredient.state = IngredientState::Cut;
}

//==================== 水槽 =======================================
ActionResult SinkStation::validateInput(const Item &item) const {
  if (item.kind != ItemKind::Plate) {
    return fail(Failure::WrongItem, "水槽只接受餐盘");
  }

  if (!item.dirtyPlate) {
    return fail(Failure::WrongItem, "餐盘已经干净，无需清洗");
  }

  if (!item.contents.empty()) {
    return fail(Failure::WrongItem, "请先在垃圾桶清空盘内食物");
  }

  return succeed("可以清洗");
}

void SinkStation::finishWork(Item &item) { item.dirtyPlate = false; }

//==================== 煮饭工位 =========================
ActionResult PotStation::pickOrPlace(Item &heldItem) {
  if (state_.item.kind == ItemKind::Empty) {
    if (!isRawRice(heldItem)) {
      return fail(Failure::WrongItem, "锅里只能放入生米");
    }

    const bool present = playerPresent_;
    PotStation::reset();
    playerPresent_ = present;

    state_.item = std::move(heldItem);
    heldItem = Item{};

    return succeed("生米已放入，按 F 开始煮饭");
  }

  if (heldItem.kind != ItemKind::Empty) {
    return fail(Failure::HandsFull, "请先空出双手，再取出米饭");
  }

  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::NotReady, "米饭尚未煮熟");
  }

  const bool burnt = state_.phase == ProcessingPhase::Burnt;

  heldItem = std::move(state_.item);

  const bool present = playerPresent_;
  PotStation::reset();
  playerPresent_ = present;

  return succeed(burnt ? "已取出烧焦米饭，只能丢入垃圾桶" : "已取出米饭");
}

ActionResult PotStation::startProcess(const GameFrame &frame) {
  if (frame.paused) {
    return fail(Failure::Paused, "游戏已暂停");
  }

  if (!validFrame(frame)) {
    return fail(Failure::NotReady, "游戏时间无效");
  }

  if (!validDuration(cookSeconds_) || !validDuration(burnDelaySeconds_)) {
    return fail(Failure::BackendUnavailable, "煮饭或烧焦等待时间配置无效");
  }

  if (state_.item.kind == ItemKind::Empty) {
    return fail(Failure::EmptyHand, "请先按 E 放入生米");
  }

  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::Busy, "煮饭已经启动，不会重新计时");
  }

  if (state_.phase == ProcessingPhase::Ready ||
      state_.phase == ProcessingPhase::Burnt) {
    return fail(Failure::NotReady, "锅内食物已经加工结束，请先取走");
  }

  if (!isRawRice(state_.item)) {
    return fail(Failure::WrongItem, "锅内不是可以加工的生米");
  }

  startedAt_ = frame.elapsedSeconds;
  lastTime_ = frame.elapsedSeconds;
  roundId_ = frame.roundId;
  lastTick_ = frame.tick;

  state_.phase = ProcessingPhase::Processing;
  state_.progress = 0.0f;
  state_.secondsUntilBurnt = 0.0;

  return succeed("开始煮饭，可以离开工位");
}

void PotStation::update(const GameFrame &frame) {
  if (state_.phase != ProcessingPhase::Processing &&
      state_.phase != ProcessingPhase::Ready) {
    return;
  }

  if (!validFrame(frame) || frame.roundId != roundId_ ||
      frame.tick <= lastTick_ || frame.elapsedSeconds < lastTime_) {
    return;
  }

  if (frame.paused && frame.elapsedSeconds != lastTime_) {
    return;
  }

  lastTime_ = frame.elapsedSeconds;
  lastTick_ = frame.tick;

  if (frame.paused) {
    return;
  }

  // 自动加工使用累计游戏时间，与玩家是否在场无关
  const double elapsed = frame.elapsedSeconds - startedAt_;

  if (elapsed < cookSeconds_) {
    state_.phase = ProcessingPhase::Processing;
    state_.progress = static_cast<float>(elapsed / cookSeconds_);
    state_.secondsUntilBurnt = 0.0;
    return;
  }

  const double waiting = elapsed - cookSeconds_;

  state_.progress = 1.0f;

  // 一帧跨过加工和烧焦两个阶段时，也能直接得到正确结果
  if (waiting >= burnDelaySeconds_) {
    state_.item.ingredient.state = IngredientState::Burnt;
    state_.phase = ProcessingPhase::Burnt;
    state_.secondsUntilBurnt = 0.0;
  } else {
    state_.item.ingredient.state = IngredientState::Cooked;
    state_.phase = ProcessingPhase::Ready;
    state_.secondsUntilBurnt = burnDelaySeconds_ - waiting;
  }
}

void PotStation::reset() {
  CookingStation::reset();

  startedAt_ = 0.0;
  lastTime_ = 0.0;
  roundId_ = 0;
  lastTick_ = 0;
}

//=================== 出餐与脏盘回收 ============================
ActionResult ServingStation::pickOrPlace(Item &heldItem) {
  // 空手按E：回收出餐后留下的脏盘
  if (heldItem.kind == ItemKind::Empty) {
    if (state_.item.kind == ItemKind::Empty) {
      return fail(Failure::NotReady, "出餐口暂时没有可回收的脏盘");
    }

    if (state_.item.kind != ItemKind::Plate || !state_.item.dirtyPlate) {
      return fail(Failure::BackendUnavailable, "出餐口的餐盘状态异常");
    }

    heldItem = std::move(state_.item);
    state_ = StationSnapshot{};

    return succeed("已取回脏盘，请到水槽清洗");
  }

  // 当前结构只能保存一个盘子，不能用新脏盘覆盖旧脏盘
  if (state_.item.kind != ItemKind::Empty) {
    return fail(Failure::Occupied, "请先取走出餐口中的脏盘");
  }

  if (heldItem.kind != ItemKind::Plate) {
    return fail(Failure::WrongItem, "请拿着装好菜品的餐盘出餐");
  }

  const DishResult dish = recipes_.inspect(heldItem);

  if (dish.status != DishStatus::Complete) {
    return fail(Failure::InvalidDish, dish.message);
  }

  if (!submitHandler_) {
    return fail(Failure::BackendUnavailable, "尚未连接订单系统");
  }

  // 先准备好回收盘和提示，C接受后只执行状态提交
  StationSnapshot returned;
  returned.item.kind = ItemKind::Plate;
  returned.item.dirtyPlate = true;

  ActionResult accepted = succeed("出餐成功，空手按 E 可取回脏盘");

  // 这里只调用一次，C 负责匹配一张订单并计分
  const ActionResult decision = submitHandler_(dish);

  if (!decision.success) {
    // 失败时玩家餐盘和出餐口都保持原状
    return decision;
  }

  state_ = std::move(returned);
  heldItem = Item{};

  return accepted;
}

//==================== 工位工厂 ======================================
std::unique_ptr<CookingStation> makeStation(const StationDefinition &definition,
                                            const RecipeBook &recipes,
                                            SubmitDishHandler &submitHandler,
                                            int &cleanPlateCount,
                                            const CookingSettings &settings) {
  if (definition.id.empty() || cleanPlateCount < 0 ||
      cleanPlateCount > kTotalPlateCount) {
    return nullptr;
  }

  if (!validDuration(settings.cutSeconds) ||
      !validDuration(settings.cookSeconds) ||
      !validDuration(settings.washSeconds) ||
      !validDuration(settings.burnDelaySeconds)) {
    return nullptr;
  }

  const IngredientId source = sourceIngredientFor(definition.kind);
  if (definition.sourceIngredient != IngredientId::None &&
      definition.sourceIngredient != source) {
    return nullptr;
  }
  if (source != IngredientId::None) {
    return std::unique_ptr<CookingStation>(
        new IngredientSourceStation(definition, source));
  }

  switch (definition.kind) {
  case StationKind::emptyArea:
    return std::unique_ptr<CookingStation>(
        new CounterStation(definition, recipes));

  case StationKind::bin:
    return std::unique_ptr<CookingStation>(new BinStation(definition));

  case StationKind::servingArea:
    return std::unique_ptr<CookingStation>(
        new ServingStation(definition, recipes, submitHandler));

  case StationKind::sinkArea:
    return std::unique_ptr<CookingStation>(
        new SinkStation(definition, settings.washSeconds));

  case StationKind::cutArea:
    return std::unique_ptr<CookingStation>(
        new CutStation(definition, settings.cutSeconds));

  case StationKind::plate:
    // 两个取盘口都引用 KitchenSystem 中同一个库存变量
    return std::unique_ptr<CookingStation>(
        new PlateSourceStation(definition, cleanPlateCount));

  case StationKind::potArea:
    return std::unique_ptr<CookingStation>(new PotStation(
        definition, settings.cookSeconds, settings.burnDelaySeconds));

  case StationKind::fryingPan:
  case StationKind::deepFryer:
  case StationKind::cup:
  case StationKind::beverageArea:
    return std::unique_ptr<CookingStation>(new PendingStation(definition));

  default:
    return nullptr;
  }
}
} // namespace kitchen