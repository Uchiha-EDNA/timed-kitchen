#ifndef KITCHEN_CONTRACTS_H
#define KITCHEN_CONTRACTS_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// 三个人传递的数据应该长什么样，调用对方时应该传哪些参数、收到什么结果

// 此文件是 A、B、C 三人的共用约定，类型和函数签名应一起同步。
// 这里定义数据和接口；具体的切配、煮饭、洗盘、订单功能仍需各成员实现。
namespace kitchen {

// 食材种类，None 表示没有指定种类。
enum class IngredientId {
  None,
  Salmon,
  Rice,
  Beef,
  Chicken,
  Bread,
  WokBeef,
  Egg
};

// 食材加工状态依次表示：原料、已切配、已煮熟、已烧焦
enum class IngredientState { Raw, Cut, Cooked, Burnt };

// 一份食材的数据，例如“已切配的一份三文鱼”。
struct Ingredient {
  IngredientId id = IngredientId::None;         // 食材种类。
  IngredientState state = IngredientState::Raw; // 当前加工状态。
};

// 物品类别依次表示：空位、单份食材、餐盘、杯子
enum class ItemKind { Empty, Ingredient, Plate, Cup };

// 杯内饮料类型：None 表示空杯，Cola 表示已接满可乐。
enum class DrinkId { None, Cola, HerbalTea };

enum class CupStyle { Glass, Porcelain };

// 一个手持物或工位物品
struct Item {
  ItemKind kind = ItemKind::Empty; // 判断当前面对空位/单份食材/餐盘
  Ingredient ingredient;           // 仅当 kind 为 Ingredient 时使用。
  std::vector<Ingredient>
      contents;                  // 仅当 kind 为 Plate 时使用，记录盘内各份食材
  bool dirtyPlate = false;       // 仅餐盘使用，true 为脏盘，false 为干净盘。
  DrinkId drink = DrinkId::None; // 仅当 kind 为 Cup 时使用,None 表示空杯，Cola
                                 // 表示已经接满可乐
  CupStyle cupStyle = CupStyle::Glass; // 仅餐杯使用

  // 玩家只有一个 Item 持物位置，装有多份食材的餐盘整体仍只占一个位置。
  // 清空物品时可以赋值 Item{}，同时清除旧食材、盘内内容和脏盘标记。
};

// 工位类型名称与地图 JSON 的 kind 保持一致。
enum class StationKind {
  emptyArea,
  bin,
  servingArea,
  salmonArea,
  riceArea,
  sinkArea,
  cutArea,
  plate,
  potArea,
  beefArea,
  chickenArea,
  breadArea,
  fryingPan,
  deepFryer,
  cup,
  beverageArea,
  wokBeefArea,
  eggArea,
  beefCutArea,
  wokArea,
  herbalTeaArea,
  porcelainCup
};

// A->B的工位定义
struct StationDefinition {
  std::string id;             // 工位唯一编号
  StationKind kind =          // 工位类型的枚举
      StationKind::emptyArea; // 多个空台可有相同类型，但 id 必须各不相同
  IngredientId sourceIngredient =
      IngredientId::None; // 取材区提供的食材；其他工位通常为 None。
};

// 拾取/放置、请求加工
enum class InteractionAction { PickOrPlace, Process };

// 失败原因：无错误、暂停、旧局请求、工位不存在、空手、手已占用、
// 工位占用、物品不合适、加工中、尚未完成、菜品无效、没有匹配订单、后端未接入。
enum class Failure {
  None,
  Paused,
  WrongRound,
  UnknownStation,
  EmptyHand,
  HandsFull,
  Occupied,
  WrongItem,
  Busy,
  NotReady,
  InvalidDish,
  NoMatchingOrder,
  BackendUnavailable
};

// 一次操作的结果
struct ActionResult {
  bool success = false;            // 是否成功执行
  Failure failure = Failure::None; // 失败原因
  std::string message;             // 给玩家看的提示
};

// C 每次推进游戏时生成一份时间快照，A、B、订单系统使用同一份数据。
// 暂停期间 paused 为 true，deltaSeconds 为 0，elapsedSeconds 不增加。
// 所有时间字段的单位都是秒，不是毫秒。

// 当前游戏的时间快照
struct GameFrame {
  std::uint64_t roundId = 0; // 当前是哪一局
  std::uint64_t tick = 0;    // 当前更新编号
  double elapsedSeconds = 0; // 本局累计经过的游戏时间，不含暂停时间
  double deltaSeconds = 0;   // 本次更新应推进的游戏时间。
  bool paused = false;       // 当前是否暂停
}; // 结构体本身不会计时，需要C的时间系统

// A 找到目标工位后，把这份请求和玩家实际持有的 Item 一起交给 B。
struct InteractionRequest {
  std::string stationId; // 需要操作的目标工位的唯一编号
  InteractionAction action =
      InteractionAction::PickOrPlace; // 本次请求的操作。拾取/放置、加工
  GameFrame frame;                    // C 提供的当前游戏时间快照
};

// A 注册的交互回调：输入请求和手持物引用，返回 B 的操作结果。
// Item& 引用的是同一个手持物，因此 B 的修改可以直接反映在 A 的玩家状态中。

// 回调类型1：接收交互请求->接收玩家手持物的可修改引用->返回操作结果
using InteractionHandler =
    std::function<ActionResult(const InteractionRequest &, Item &)>;

// 回调类型2：
//  A 注册的时间获取函数：每次调用，返回 C 当前的时间快照。
using GameFrameProvider = std::function<GameFrame()>;

// 菜品识别状态：空盘、未完成、已完成、无效。
enum class DishStatus { EmptyPlate, Incomplete, Complete, Invalid };

// 菜品识别结果
struct DishResult {
  DishStatus status = DishStatus::Invalid; // 空盘、未完成、完成、无效
  std::string recipeId;                    // 完成菜品的编号，仅 Complete
                        // 时非空，必须与共用菜谱表中的编号一致。
  std::string message; // UTF-8 识别说明，例如缺少熟米饭或食材已烧焦。
};

// ！工位！加工阶段：空闲、加工中、加工完成、已烧焦。
enum class ProcessingPhase { Idle, Processing, Ready, Burnt };

// 工位状态的只读副本，供 A 显示物品和进度，不用于直接修改 B 内部状态。
struct StationSnapshot {
  Item item;                                     // 工位当前保存的物品。
  ProcessingPhase phase = ProcessingPhase::Idle; // 当前加工阶段。
  float progress = 0; // 加工进度，进度范围为 0～1，例如 0.5 表示完成一半。
  double secondsUntilBurnt = 0; // 到烧焦还剩多少游戏秒

  // item 代表最上面的一只盘子。下面只允许叠放同样清洁状态的空盘。
  int extraPlates = 0;
  int plateCount() const {
    return item.kind == ItemKind::Plate ? 1 + extraPlates : 0;
  }
};

// C 提供订单提交回调：接受一道已识别的菜品，并且只结算一次订单与分数。
// 提交失败时订单和分数保持不变；回调内部不能再次调用 B 的交互入口。

// 回调类型3：C提供的订单提交函数：输入识别完成的菜品->返回是否提交成功
using SubmitDishHandler = std::function<ActionResult(const DishResult &)>;

// B 的加工系统需要继承此接口，并实现所有带“= 0”的函数。
// 本接口本身不能直接实例化，也不会自动实现任何加工行为。
class IKitchenSystem {
public:
  virtual ~IKitchenSystem() =
      default; // 通过接口销毁具体实现时，正确执行派生类析构。

  // B实现一次工位操作：检查工位、暂停状态、物品等->判断能否执行->成功时修改工位和手持物
  virtual ActionResult interact(const InteractionRequest &request,
                                Item &heldItem) = 0;

  // B根据统一游戏时间推进加工，同时要处理暂停、重复帧、旧数据
  virtual void update(const GameFrame &frame) = 0;

  // 返回指定工位的状态副本（当前物品、阶段、进度），函数本身不改变工位状态。
  virtual StationSnapshot snapshot(const std::string &stationId) const = 0;

  // 识别餐盘是否满足菜谱要求，只查询，不消费餐盘，也不结算订单。
  virtual DishResult inspectDish(const Item &item) const = 0;

  // 要求 B 根据地图工位定义初始化或重置系统。
  // 应清空旧工位状态、加工进度和计时信息。
  virtual void reset(const std::vector<StationDefinition> &stations,
                     const GameFrame &frame) = 0;

  // 让 B 保存 C 提供的订单提交函数
  virtual void setSubmitDishHandler(SubmitDishHandler handler) = 0;
};

} // namespace kitchen
#endif
