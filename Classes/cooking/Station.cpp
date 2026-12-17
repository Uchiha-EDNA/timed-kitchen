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

// 空盘指没有食物的盘子，干净和脏的都可以形成各自的盘堆。
bool isEmptyPlate(const Item &item) {
  return item.kind == ItemKind::Plate && item.contents.empty();
}

// 普通台面使用此函数叠放同类空盘，出餐口按交付结果累积脏盘。
ActionResult stackPlate(StationSnapshot &state, Item &hand) {
  if (!isEmptyPlate(hand))
    return fail(Failure::WrongItem, u8"这里只能叠放没有食物的餐盘");

  if (state.item.kind == ItemKind::Empty) {
    state.item = std::move(hand);
    state.extraPlates = 0;
  } else {
    if (!isEmptyPlate(state.item))
      return fail(Failure::Occupied, u8"请先取走台面上的物品");
    if (state.item.dirtyPlate != hand.dirtyPlate)
      return fail(Failure::WrongItem, u8"干净盘和脏盘不能混放");
    if (state.plateCount() >= kTotalPlateCount)
      return fail(Failure::Occupied, u8"这摞盘子已经满了");
    ++state.extraPlates;
  }
  hand = Item{};
  return succeed(state.item.dirtyPlate ? u8"已放下脏盘" : u8"已放下干净空盘");
}

// 额外盘数只保存在工位上，交给玩家的始终是单只盘子。
ActionResult takePlate(StationSnapshot &state, Item &hand) {
  if (state.plateCount() == 0)
    return fail(Failure::NotReady, u8"这摞盘子已取完");
  if (state.extraPlates > 0) {
    hand = state.item;
    --state.extraPlates;
  } else {
    hand = std::move(state.item);
    state = StationSnapshot{};
  }
  return succeed(hand.dirtyPlate ? u8"已取走一只脏盘，请到水槽清洗"
                                 : u8"已取走一只餐盘");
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
  case StationKind::wokBeefArea:
    return IngredientId::WokBeef;
  case StationKind::eggArea:
    return IngredientId::Egg;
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
  case IngredientId::WokBeef:
    return "已取得一份待切的生牛肉";
  case IngredientId::Egg:
    return "已取得一枚生鸡蛋";
  default:
    return nullptr;
  }
}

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

// 取盘台初始只有干净盘，取空后可改放脏盘。
void PlateSourceStation::reset() {
  CookingStation::reset();
  if (initialPlateCount_ > 0) {
    state_.item.kind = ItemKind::Plate;
    state_.extraPlates = initialPlateCount_ - 1;
  }
}

ActionResult PlateSourceStation::pickOrPlace(Item &heldItem) {
  if (heldItem.kind == ItemKind::Empty)
    return takePlate(state_, heldItem);
  return stackPlate(state_, heldItem);
}

//==================== 普通台面与装盘 ========================

// 初始盘子是普通台面上的物品，取空后该台面仍可放置其他物品。
void CounterStation::reset() {
    CookingStation::reset();
    if (initialPlateCount_ > 0) {
        state_.item.kind = ItemKind::Plate;
        state_.item.dirtyPlate = false;
        state_.extraPlates = initialPlateCount_ - 1;
    }
}

ActionResult CounterStation::pickOrPlace(Item &heldItem) {
  // 食物烧焦了
  if (isBurntIngredient(heldItem)) {
    return fail(Failure::WrongItem, u8"烧焦食材只能丢入垃圾桶");
  }
  // 台面为空
  if (state_.item.kind == ItemKind::Empty) {
    if (heldItem.kind == ItemKind::Empty) {
      return fail(Failure::EmptyHand, u8"台面为空，手里也没有物品");
    }
    if (heldItem.kind != ItemKind::Ingredient &&
        heldItem.kind != ItemKind::Plate && heldItem.kind != ItemKind::Cup) {
      return fail(Failure::WrongItem, u8"该物品不能放在台面上");
    }
    state_.item = std::move(heldItem);
    heldItem = Item{};
    return succeed(u8"已将物品放到台面");
  }

  if (heldItem.kind == ItemKind::Empty) {
    if (state_.item.kind == ItemKind::Plate)
      return takePlate(state_, heldItem);
    heldItem = std::move(state_.item);
    state_ = StationSnapshot{};
    return succeed(u8"已取走台面上的物品");
  }

  if (state_.item.kind == ItemKind::Plate && heldItem.kind == ItemKind::Plate)
    return stackPlate(state_, heldItem);

  // 桌上是散装食材，手里是盘子。校验通过后把装好的盘子留在桌上。
  if (state_.item.kind == ItemKind::Ingredient &&
      heldItem.kind == ItemKind::Plate) {
    const auto checked =
        recipes_.canAddToPlate(heldItem, state_.item.ingredient);
    if (!checked.success)
      return checked;
    heldItem.contents.push_back(state_.item.ingredient);
    state_.item = std::move(heldItem);
    heldItem = Item{};
    return succeed(u8"桌上的食材已装盘");
  }

  if (state_.item.kind == ItemKind::Plate &&
      heldItem.kind == ItemKind::Ingredient) {
    if (state_.extraPlates > 0)
      return fail(Failure::WrongItem, u8"请取出单只干净盘再装盘");
    const ActionResult checked =
        recipes_.canAddToPlate(state_.item, heldItem.ingredient);
    if (!checked.success) {
      return checked;
    }
    state_.item.contents.push_back(heldItem.ingredient);
    heldItem = Item{};
    return succeed(u8"食材已加入餐盘");
  }

  return fail(Failure::Occupied, u8"台面已被占用，请先取走原物品");
}

//==================== 垃圾桶 ========================
ActionResult BinStation::pickOrPlace(Item &heldItem) {
  if (heldItem.kind == ItemKind::Empty) {
    return fail(Failure::EmptyHand, u8"手里没有可丢弃的物品");
  }
  if (heldItem.kind == ItemKind::Plate) {
    if (heldItem.contents.empty()) {
      return fail(Failure::NotReady, u8"餐盘已经为空");
    }
    heldItem.contents.clear();
    return succeed(heldItem.dirtyPlate ? u8"食物已清空，餐盘仍需清洗"
                                       : u8"已清空盘内食物");
  }
  if (heldItem.kind == ItemKind::Cup) {
    // 一次性杯子连同饮料一起丢弃
    heldItem = Item{};
    return succeed(u8"已丢弃一次性杯子");
  }
  if (heldItem.kind != ItemKind::Ingredient) {
    return fail(Failure::WrongItem, u8"该物品不能丢弃");
  }
  heldItem = Item{};
  return succeed(u8"已丢弃食材");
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
      item.ingredient.id != acceptedIngredient_ ||
      item.ingredient.state != IngredientState::Raw) {
    return fail(Failure::WrongItem, acceptedIngredient_ == IngredientId::WokBeef
                                        ? "砧板只接受未切的生牛肉"
                                        : "砧板只接受未切的生三文鱼");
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
ActionResult AutoCookingStation::pickOrPlace(Item &heldItem) {
  if (state_.item.kind == ItemKind::Empty) {
    if (heldItem.kind == ItemKind::Empty) {
      return fail(Failure::EmptyHand, u8"请先拿取原料或空杯");
    }

    const ActionResult checked = validateInput(heldItem);

    if (!checked.success) {
      return checked;
    }

    const bool present = playerPresent_;
    reset();
    playerPresent_ = present;
    state_.item = std::move(heldItem);
    heldItem = Item{};
    return succeed(u8"物品已放入，按 F 开始加工");
  }

  if (heldItem.kind != ItemKind::Empty) {
    return fail(Failure::HandsFull, u8"请先空出双手再取物品");
  }
  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::NotReady, u8"正在加工，请等待完成");
  }

  const bool burnt = state_.phase == ProcessingPhase::Burnt;
  heldItem = std::move(state_.item);
  const bool present = playerPresent_;
  reset();
  playerPresent_ = present;
  return succeed(burnt ? u8"已取出烧焦食物，请丢入垃圾桶"
                       : u8"已取走工位上的物品");
}

ActionResult AutoCookingStation::startProcess(const GameFrame &frame) {
  if (frame.paused) {
    return fail(Failure::Paused, u8"游戏已暂停");
  }
  if (!validFrame(frame)) {
    return fail(Failure::NotReady, u8"游戏时间无效");
  }
  if (!validDuration(duration_) || (canBurn_ && !validDuration(burnDelay_))) {
    return fail(Failure::BackendUnavailable, u8"加工时间配置无效");
  }
  if (state_.item.kind == ItemKind::Empty) {
    return fail(Failure::EmptyHand, u8"请先按 E 放入物品");
  }
  if (state_.phase == ProcessingPhase::Processing) {
    return fail(Failure::Busy, u8"加工已启动，不会重新计时");
  }
  if (state_.phase == ProcessingPhase::Ready ||
      state_.phase == ProcessingPhase::Burnt) {
    return fail(Failure::NotReady, u8"加工已结束，请先取走物品");
  }
  const ActionResult checked = validateInput(state_.item);
  if (!checked.success) {
    return checked;
  }

  startedAt_ = frame.elapsedSeconds;
  lastTime_ = frame.elapsedSeconds;
  roundId_ = frame.roundId;
  lastTick_ = frame.tick;
  state_.phase = ProcessingPhase::Processing;
  state_.progress = 0.0f;
  state_.secondsUntilBurnt = 0.0;
  return succeed(u8"加工已启动，可以离开工位");
}

void AutoCookingStation::update(const GameFrame &frame) {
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

  const double elapsed = frame.elapsedSeconds - startedAt_;
  if (elapsed + 1e-9 < duration_) {
    state_.progress = static_cast<float>(elapsed / duration_);
    state_.secondsUntilBurnt = 0.0;
    return;
  }

  // 完成转换只执行一次；一帧跨过完成和烧焦时仍能得到正确结果。
  if (state_.phase == ProcessingPhase::Processing) {
    finishWork(state_.item);
  }
  state_.progress = 1.0f;
  state_.phase = ProcessingPhase::Ready;

  if (!canBurn_) {
    state_.secondsUntilBurnt = 0.0;
    return;
  }

  const double waiting = (std::max)(0.0, elapsed - duration_);
  if (waiting >= burnDelay_) {
    state_.item.ingredient.state = IngredientState::Burnt;
    state_.phase = ProcessingPhase::Burnt;
    state_.secondsUntilBurnt = 0.0;
  } else {
    state_.secondsUntilBurnt = burnDelay_ - waiting;
  }
}

void AutoCookingStation::reset() {
  CookingStation::reset();
  startedAt_ = 0.0;
  lastTime_ = 0.0;
  roundId_ = 0;
  lastTick_ = 0;
}

ActionResult FryingPanStation::validateInput(const Item &item) const {
  if (item.kind != ItemKind::Ingredient ||
      item.ingredient.id != IngredientId::Beef ||
      item.ingredient.state != IngredientState::Raw) {
    return fail(Failure::WrongItem, u8"煎锅只接受生牛肉饼");
  }
  return succeed(u8"可以煎牛肉");
}

void FryingPanStation::finishWork(Item &item) {
  item.ingredient.state = IngredientState::Cooked;
}

ActionResult DeepFryerStation::validateInput(const Item &item) const {
  if (item.kind != ItemKind::Ingredient ||
      item.ingredient.id != IngredientId::Chicken ||
      item.ingredient.state != IngredientState::Raw) {
    return fail(Failure::WrongItem, u8"炸锅只接受生鸡肉");
  }
  return succeed(u8"可以炸鸡");
}

void DeepFryerStation::finishWork(Item &item) {
  item.ingredient.state = IngredientState::Cooked;
}

ActionResult WokStation::validateInput(const Item &item) const {
  const bool cutBeef = item.ingredient.id == IngredientId::WokBeef &&
                       item.ingredient.state == IngredientState::Cut;
  const bool rawEgg = item.ingredient.id == IngredientId::Egg &&
                      item.ingredient.state == IngredientState::Raw;
  if (item.kind != ItemKind::Ingredient || (!cutBeef && !rawEgg)) {
    return fail(Failure::WrongItem, u8"炒锅只接受切好的牛肉或生鸡蛋");
  }
  return succeed(u8"可以开始炒制");
}

void WokStation::finishWork(Item &item) {
  item.ingredient.state = IngredientState::Cooked;
}

ActionResult BeverageStation::validateInput(const Item &item) const {
  if (item.kind != ItemKind::Cup || item.drink != DrinkId::None) {
    return fail(Failure::WrongItem, u8"饮料机只接受空杯");
  }
  return succeed(u8"可以接饮料");
}

void BeverageStation::finishWork(Item &item) { item.drink = drink_; }

ActionResult CupSourceStation::pickOrPlace(Item &heldItem) {
  if (heldItem.kind != ItemKind::Empty) {
    return fail(Failure::HandsFull, u8"请先空出双手再取杯子");
  }
  heldItem = Item{};
  heldItem.kind = ItemKind::Cup;
  heldItem.cupStyle = style_;
  return succeed(u8"已取得一个空杯");
}

ActionResult ServingStation::pickOrPlace(Item& heldItem) {
    // 出餐口桌面只保存没有食物的脏盘堆。
    if (state_.item.kind != ItemKind::Empty &&
        (!isEmptyPlate(state_.item) || !state_.item.dirtyPlate)) {
        return fail(Failure::BackendUnavailable, u8"出餐口的脏盘堆状态异常");
    }

    // 空手时每次拿走一只，其他脏盘继续留在桌面。
    if (heldItem.kind == ItemKind::Empty) {
        return takePlate(state_, heldItem);
    }

    if (heldItem.kind != ItemKind::Plate && heldItem.kind != ItemKind::Cup) {
        return fail(Failure::WrongItem, u8"请使用餐盘或满杯饮料出餐");
    }

    const DishResult dish = recipes_.inspect(heldItem);
    if (dish.status != DishStatus::Complete) {
        return fail(Failure::InvalidDish, dish.message);
    }
    if (!submitHandler_) {
        return fail(Failure::BackendUnavailable, u8"尚未连接订单系统");
    }

    const bool usesPlate = heldItem.kind == ItemKind::Plate;
    if (usesPlate && state_.plateCount() >= kTotalPlateCount) {
        return fail(Failure::Occupied, u8"出餐口盘堆数量异常，请先回收餐盘");
    }

    // 先在副本中准备回收结果，订单拒收时不改变现有盘堆。
    StationSnapshot returned = state_;
    if (usesPlate) {
        if (returned.item.kind == ItemKind::Empty) {
            returned = StationSnapshot{};
            returned.item.kind = ItemKind::Plate;
            returned.item.dirtyPlate = true;
        }
        else {
            ++returned.extraPlates;
        }
    }
    // 杯装饮料不产生脏餐盘，也不会清空原有脏盘堆。
    ActionResult accepted = succeed(
        usesPlate ? u8"出餐成功，脏盘已叠放在出餐口"
        : u8"饮料出餐成功，原有脏盘保留");

    const ActionResult decision = submitHandler_(dish);
    if (!decision.success) {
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
                                            int initialPlateCount,
                                            const CookingSettings &settings) {
  if (definition.id.empty() || initialPlateCount < 0 ||
      initialPlateCount > kTotalPlateCount) {
    return nullptr;
  }

  // 检查全部加工时间，以及烧焦警示时间的范围
  if (!validDuration(settings.cutSeconds) ||
      !validDuration(settings.cookSeconds) ||
      !validDuration(settings.washSeconds) ||
      !validDuration(settings.burnDelaySeconds) ||
      !validDuration(settings.burnWarningSeconds) ||
      !validDuration(settings.panCookSeconds) ||
      !validDuration(settings.deepFrySeconds) ||
      !validDuration(settings.beverageFillSeconds) ||
      !validDuration(settings.beefCutSeconds) ||
      !validDuration(settings.wokCookSeconds) ||
      !validDuration(settings.herbalTeaFillSeconds) ||
      settings.burnWarningSeconds > settings.burnDelaySeconds) {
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
        new CounterStation(definition, recipes, initialPlateCount));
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
      return std::unique_ptr<CookingStation>(
          new CounterStation(definition, recipes, initialPlateCount));
  case StationKind::potArea:
    return std::unique_ptr<CookingStation>(new PotStation(
        definition, settings.cookSeconds, settings.burnDelaySeconds));
  case StationKind::fryingPan:
    return std::unique_ptr<CookingStation>(new FryingPanStation(
        definition, settings.panCookSeconds, settings.burnDelaySeconds));
  case StationKind::deepFryer:
    return std::unique_ptr<CookingStation>(new DeepFryerStation(
        definition, settings.deepFrySeconds, settings.burnDelaySeconds));
  case StationKind::cup:
    return std::unique_ptr<CookingStation>(new CupSourceStation(definition));
  case StationKind::beverageArea:
    return std::unique_ptr<CookingStation>(
        new BeverageStation(definition, settings.beverageFillSeconds));
  case StationKind::beefCutArea:
    return std::unique_ptr<CookingStation>(new CutStation(
        definition, settings.beefCutSeconds, IngredientId::WokBeef));
  case StationKind::wokArea:
    return std::unique_ptr<CookingStation>(new WokStation(
        definition, settings.wokCookSeconds, settings.burnDelaySeconds));
  case StationKind::herbalTeaArea:
    return std::unique_ptr<CookingStation>(new BeverageStation(
        definition, settings.herbalTeaFillSeconds, DrinkId::HerbalTea));
  case StationKind::porcelainCup:
    return std::unique_ptr<CookingStation>(
        new CupSourceStation(definition, CupStyle::Porcelain));
  default:
    return nullptr;
  }
}
} // namespace kitchen
