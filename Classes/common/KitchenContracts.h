#ifndef KITCHEN_CONTRACTS_H
#define KITCHEN_CONTRACTS_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace kitchen {

// Contract v2: canonical workstation names shared by A, B and C.
// Values are copied, never transferred as raw owning pointers.
enum class IngredientId { None, Salmon, Rice, Nori, Eel };
enum class IngredientState { Raw, Cut, Cooked, Burnt };

struct Ingredient {
    IngredientId id = IngredientId::None;
    IngredientState state = IngredientState::Raw;
};

enum class ItemKind { Empty, Ingredient, Plate };

struct Item {
    ItemKind kind = ItemKind::Empty;
    Ingredient ingredient;                  // Used only for Ingredient.
    std::vector<Ingredient> contents;        // Used only for Plate.
    // A player has exactly one Item slot. A plate plus its contents is one Item.
};

enum class StationKind {
    emptyArea, bin, servingArea, salmonArea, riceArea,
    sinkArea, cutArea, plate, potArea
};

struct StationDefinition {
    std::string id;                          // Must equal the map JSON id.
    StationKind kind = StationKind::emptyArea;
    IngredientId sourceIngredient = IngredientId::None;
};

enum class InteractionAction { PickOrPlace, Process }; // E and F respectively.
enum class Failure {
    None, Paused, WrongRound, UnknownStation, EmptyHand, HandsFull,
    Occupied, WrongItem, Busy, NotReady, InvalidDish, NoMatchingOrder,
    BackendUnavailable
};

struct ActionResult {
    bool success = false;
    Failure failure = Failure::None;
    std::string message;                     // UTF-8; A displays it.
};

// C creates exactly one frame snapshot per simulation update.
// During pause: paused=true, deltaSeconds=0, elapsedSeconds stays constant.
struct GameFrame {
    std::uint64_t roundId = 0;               // Changes on restart/map change.
    std::uint64_t tick = 0;                  // Identifies one update snapshot.
    double elapsedSeconds = 0;
    double deltaSeconds = 0;
    bool paused = false;
};

struct InteractionRequest {
    std::string stationId;
    InteractionAction action = InteractionAction::PickOrPlace;
    GameFrame frame;
};

using InteractionHandler = std::function<ActionResult(const InteractionRequest&, Item&)>;
using GameFrameProvider = std::function<GameFrame()>;

enum class DishStatus { EmptyPlate, Incomplete, Complete, Invalid };
struct DishResult {
    DishStatus status = DishStatus::Invalid;
    std::string recipeId;                    // Nonempty only for Complete.
    std::string message;                     // UTF-8 explanation.
};

enum class ProcessingPhase { Idle, Processing, Ready, Burnt };
struct StationSnapshot {
    Item item;
    ProcessingPhase phase = ProcessingPhase::Idle;
    float progress = 0;                      // [0,1], not elapsed wall time.
    double secondsUntilBurnt = 0;
};

// C implements this callback. Accept and score an order exactly once.
// On failure it must leave orders/score unchanged. It must not reenter B.
using SubmitDishHandler = std::function<ActionResult(const DishResult&)>;

class IKitchenSystem {
public:
    virtual ~IKitchenSystem() = default;

    // B validates the complete action before changing hand or station state.
    // Failure: hand/station unchanged. Success: changes are already committed.
    // Starting a process is a success; completion is reported by snapshot().
    virtual ActionResult interact(const InteractionRequest& request,
                                  Item& heldItem) = 0;

    // C calls this once for a tick. Duplicate ticks must not advance twice.
    // Ignore time progression while paused; never poll system time or schedule
    // independent cooker/burn timers. Reject obsolete roundIds.
    virtual void update(const GameFrame& frame) = 0;
    virtual StationSnapshot snapshot(const std::string& stationId) const = 0;
    virtual DishResult inspectDish(const Item& plate) const = 0;

    // Rebuild B's instances from ids/types; clear ALL items/progress/deadlines.
    // frame.elapsedSeconds must be zero for a new round.
    virtual void reset(const std::vector<StationDefinition>& stations,
                       const GameFrame& frame) = 0;
    virtual void setSubmitDishHandler(SubmitDishHandler handler) = 0;
};

} // namespace kitchen
#endif
