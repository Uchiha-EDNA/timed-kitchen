#ifndef KITCHEN_CONTRACTS_H
#define KITCHEN_CONTRACTS_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// 此文件是 A、B、C 三人的共用约定，类型和函数签名应一起同步。
// 本版保留 B 的全部修改，只翻译和补充注释，不改变接口或加工规则。
// 这里定义数据和接口；具体的切配、煮饭、洗盘、订单功能仍需各成员实现。
namespace kitchen {

// 食材种类：本次 B 的版本只保留三文鱼和米饭，None 表示没有食材种类。
enum class IngredientId { None, Salmon, Rice };

// 食材加工状态依次表示：原料、已切配、已煮熟、已烧焦。
// 这些值只是状态名称；哪些食材可以执行哪种加工，由 B 的实现判断。
enum class IngredientState { Raw, Cut, Cooked, Burnt };

// 一份食材的数据，例如“已切配的一份三文鱼”。
struct Ingredient {
    IngredientId id = IngredientId::None;           // 食材种类。
    IngredientState state = IngredientState::Raw;   // 当前加工状态。
};

// 物品类别依次表示：空位、单份食材、餐盘。
// 玩家空手使用 Empty；它与空台工位 emptyArea 是两个不同概念。
enum class ItemKind { Empty, Ingredient, Plate };

// 玩家手持物和工位上的物品使用同一种数据结构，避免各模块另存一套状态。
struct Item {
    ItemKind kind = ItemKind::Empty;          // 决定下面哪些字段有效。
    Ingredient ingredient;                   // 仅当 kind 为 Ingredient 时使用。
    std::vector<Ingredient> contents;         // 仅当 kind 为 Plate 时使用，记录盘内各份食材。
    bool dirtyPlate = false;                 // B 新增：仅餐盘使用，true 为脏盘，false 为干净盘。

    // 玩家只有一个 Item 持物位置，装有多份食材的餐盘整体仍只占一个位置。
    // 清空物品时可以赋值 Item{}，同时清除旧食材、盘内内容和脏盘标记。
};

// 工位类型名称与地图 JSON 的 kind 保持一致，注意大小写。
// 依次为：空台、垃圾桶、出餐口、三文鱼取材区、米饭取材区、水槽、砧板、餐盘区、煮锅。
enum class StationKind {
    emptyArea, bin, servingArea, salmonArea, riceArea,
    sinkArea, cutArea, plate, potArea
};

// A 把地图转换成这份工位定义列表，交给 B 创建每个工位的运行状态。
// 这里只描述编号和用途，不包含图片坐标，因此 B 不必处理场景透视或选框位置。
struct StationDefinition {
    std::string id;                                // 必须与地图 JSON 的 id 完全一致。
    StationKind kind = StationKind::emptyArea;     // 多个空台可有相同类型，但 id 必须各不相同。
    IngredientId sourceIngredient = IngredientId::None; // 取材区提供的食材；其他工位通常为 None。
};

// E 对应拾取或放置，F 对应请求加工；具体允许什么操作，由 B 按工位类型判断。
enum class InteractionAction { PickOrPlace, Process };

// 失败原因依次表示：无错误、暂停、旧局请求、工位不存在、空手、手已占用、
// 工位占用、物品不合适、加工中、尚未完成、菜品无效、没有匹配订单、后端未接入。
enum class Failure {
    None, Paused, WrongRound, UnknownStation, EmptyHand, HandsFull,
    Occupied, WrongItem, Busy, NotReady, InvalidDish, NoMatchingOrder,
    BackendUnavailable
};

// B 返回这份结果，A 根据它显示操作反馈。
struct ActionResult {
    bool success = false;                    // 是否接受并成功执行了这次操作。
    Failure failure = Failure::None;          // 失败时填写原因；成功时通常为 None。
    std::string message;                     // UTF-8 提示文字，由 A 显示。
};

// C 每次推进游戏时生成一份时间快照，A、B、订单系统使用同一份数据。
// 暂停期间 paused 为 true，deltaSeconds 为 0，elapsedSeconds 不增加。
// 所有时间字段的单位都是秒，不是毫秒。
struct GameFrame {
    std::uint64_t roundId = 0;                // 重开或切换地图时更换编号，用来排除旧局请求。
    std::uint64_t tick = 0;                   // 本次更新编号，避免同一帧被重复推进。
    double elapsedSeconds = 0;               // 本局累计经过的游戏时间，不含暂停时间。
    double deltaSeconds = 0;                 // 本次更新应推进的游戏时间。
    bool paused = false;                     // 当前是否暂停。
};

// A 找到目标工位后，把这份请求和玩家实际持有的 Item 一起交给 B。
struct InteractionRequest {
    std::string stationId;                   // 目标工位的唯一编号，例如 riceArea 或 plate_01。
    InteractionAction action = InteractionAction::PickOrPlace; // 本次请求的操作。
    GameFrame frame;                          // C 提供的当前游戏时间。
};

// A 注册的交互回调：输入请求和手持物引用，返回 B 的操作结果。
// Item& 引用的是同一个手持物，因此 B 的修改可以直接反映在 A 的玩家状态中。
using InteractionHandler = std::function<ActionResult(const InteractionRequest&, Item&)>;

// A 注册的时间获取函数：每次调用，返回 C 当前的时间快照。
using GameFrameProvider = std::function<GameFrame()>;

// 菜品识别状态依次表示：空盘、未完成、已完成、无效。
enum class DishStatus { EmptyPlate, Incomplete, Complete, Invalid };

struct DishResult {
    DishStatus status = DishStatus::Invalid;  // B 对餐盘内容的识别结果。
    std::string recipeId;                    // 仅 Complete 时非空，必须与共用菜谱表中的编号一致。
    std::string message;                     // UTF-8 说明，例如缺少熟米饭或食材已烧焦。
};

// 工位加工阶段依次表示：空闲、加工中、加工完成、已烧焦。
enum class ProcessingPhase { Idle, Processing, Ready, Burnt };

// 工位状态的只读副本，供 A 显示物品和进度，不用于直接修改 B 内部状态。
struct StationSnapshot {
    Item item;                               // 工位当前保存的物品。
    ProcessingPhase phase = ProcessingPhase::Idle; // 当前加工阶段。
    float progress = 0;                      // 进度范围为 0～1，例如 0.5 表示完成一半。
    double secondsUntilBurnt = 0;            // 到烧焦还剩多少游戏秒，适用阶段由 B 约定。
};

// C 提供订单提交回调：接受一道已识别的菜品，并且只结算一次订单与分数。
// 提交失败时订单和分数保持不变；回调内部不能再次调用 B 的交互入口。
using SubmitDishHandler = std::function<ActionResult(const DishResult&)>;

// B 的加工系统需要继承此接口，并实现所有带“= 0”的函数。
// 本接口本身不能直接实例化，也不会自动实现任何加工行为。
class IKitchenSystem {
public:
    virtual ~IKitchenSystem() = default;     // 通过接口销毁具体实现时，正确执行派生类析构。

    // 执行一次工位交互。B 先校验全部条件，再修改手持物或工位状态。
    // 失败时双方状态不变；成功返回时，本次状态修改已经提交。
    // “成功开始加工”也算成功，不代表已经加工完成；完成情况通过 snapshot 查询。
    virtual ActionResult interact(const InteractionRequest& request,
                                  Item& heldItem) = 0;

    // C 每帧调用一次，同一个 roundId/tick 不得重复推进加工。
    // 暂停时停止计时；不读取系统时间，也不为煮锅或烧焦另设独立计时器。
    // 丢弃旧 roundId 的更新，防止上一局的加工状态影响新一局。
    virtual void update(const GameFrame& frame) = 0;

    // 返回指定工位的状态副本，函数本身不改变工位状态。
    virtual StationSnapshot snapshot(const std::string& stationId) const = 0;

    // 识别餐盘是否满足菜谱要求，只查询，不消费餐盘，也不结算订单。
    // 脏盘的判定规则需要与 B 的具体实现保持一致，本头文件只保存 dirtyPlate 标记。
    virtual DishResult inspectDish(const Item& plate) const = 0;

    // 按地图工位列表初始化或重置 B 的运行状态。
    // 清空所有工位物品、加工进度和截止时间；新局 frame.elapsedSeconds 应为 0。
    virtual void reset(const std::vector<StationDefinition>& stations,
                       const GameFrame& frame) = 0;

    // 保存 C 提供的订单提交回调，在出餐操作中调用它。
    virtual void setSubmitDishHandler(SubmitDishHandler handler) = 0;
};

} // 命名空间 kitchen 结束。
#endif
