#include "order/RoundController.h"

#include <algorithm>

#include "scene/KitchenScene.h"
#include "world/KitchenLayout.h"

USING_NS_CC;

namespace kitchen {
    namespace {

        StationKind parseStationKind(const std::string& kind) {
            if (kind == "bin") return StationKind::bin;
            if (kind == "servingArea") return StationKind::servingArea;
            if (kind == "salmonArea") return StationKind::salmonArea;
            if (kind == "riceArea") return StationKind::riceArea;
            if (kind == "sinkArea") return StationKind::sinkArea;
            if (kind == "cutArea") return StationKind::cutArea;
            if (kind == "plate") return StationKind::plate;
            if (kind == "potArea") return StationKind::potArea;
            return StationKind::emptyArea;
        }

        IngredientId parseIngredient(const std::string& name) {
            if (name == "salmon") return IngredientId::Salmon;
            if (name == "rice") return IngredientId::Rice;
            return IngredientId::None;
        }

        std::vector<StationDefinition> makeStationDefinitions(const KitchenLayout& layout) {
            std::vector<StationDefinition> defs;
            defs.reserve(layout.stations.size());
            for (const auto& station : layout.stations) {
                StationDefinition def;
                def.id = station.id;
                def.kind = parseStationKind(station.kind);
                def.sourceIngredient = parseIngredient(station.sourceIngredient);
                defs.push_back(def);
            }
            return defs;
        }

    }  // namespace

    RoundController* RoundController::create(::KitchenScene* scene, const LevelDef& level) {
        auto* node = new RoundController();
        if (node != nullptr && node->init(scene, level)) {
            node->autorelease();
            return node;
        }
        delete node;
        return nullptr;
    }

    bool RoundController::init(::KitchenScene* scene, const LevelDef& level) {
        if (!Node::init()) {
            return false;
        }
        _scene = scene;
        _level = level;
        _orders.configure(_level);

        if (_scene != nullptr) {
            _scene->setGameFrameProvider([this]() { return _frame; });
        }

        // 负数优先级：比场景、角色都先执行，保证本帧时间是新的。
        scheduleUpdateWithPriority(-100);
        return true;
    }

    void RoundController::setBackend(IKitchenSystem* backend) {
        _backend = backend;
        if (_backend != nullptr) {
            installSubmitHandler();
        }
    }

    void RoundController::installSubmitHandler() {
        if (_backend == nullptr) {
            return;
        }
        _backend->setSubmitDishHandler([this](const DishResult& dish) {
            return submitDish(dish);
            });
    }

    void RoundController::startRound() {
        ++_frame.roundId;            // 新局，旧请求自动失效
        _frame.tick = 0;
        _frame.elapsedSeconds = 0.0;
        _frame.deltaSeconds = 0.0;
        _frame.paused = false;

        _orders.configure(_level);

        if (_backend != nullptr) {
            installSubmitHandler();
            _backend->reset(makeStationDefinitions(_scene->layout()), _frame);
        }
        if (_scene != nullptr) {
            _scene->resetRoundView();
            _scene->setGameplayPaused(false);
        }

        _state = State::Playing;
        _endedNotified = false;
        notifyStateChanged();
    }

    void RoundController::restartRound() {
        startRound();
    }

    void RoundController::pauseGame() {
        if (_state != State::Playing) {
            return;
        }
        _state = State::Paused;
        _frame.paused = true;
        _frame.deltaSeconds = 0.0;
        if (_scene != nullptr) {
            _scene->setGameplayPaused(true);
        }
        notifyStateChanged();
    }

    void RoundController::resumeGame() {
        if (_state != State::Paused) {
            return;
        }
        _state = State::Playing;
        _frame.paused = false;
        _frame.deltaSeconds = 0.0;
        if (_scene != nullptr) {
            _scene->setGameplayPaused(false);
        }
        notifyStateChanged();
    }

    void RoundController::endLevel() {
        if (_state == State::Ended) {
            return;
        }
        _state = State::Ended;
        _frame.paused = true;
        _frame.deltaSeconds = 0.0;
        if (_scene != nullptr) {
            _scene->setGameplayPaused(true);
        }
        notifyStateChanged();
        if (!_endedNotified) {
            _endedNotified = true;
            if (onLevelEnded) {
                onLevelEnded(_orders.score(), _orders.passed());
            }
        }
    }

    void RoundController::notifyStateChanged() {
        if (onStateChanged) {
            onStateChanged();
        }
    }

    void RoundController::update(float dt) {
        if (_state != State::Playing) {
            return;   // 暂停/结算：时间不动，B 也不推进
        }

        double step = dt;
        if (step < 0.0) step = 0.0;
        if (step > 0.1) step = 0.1;   // 卡顿保护：一次最多推进 0.1 秒

        ++_frame.tick;
        _frame.deltaSeconds = step;
        _frame.elapsedSeconds += step;
        _frame.paused = false;

        _orders.advance(_frame.elapsedSeconds);

        if (_backend != nullptr) {
            _backend->update(_frame);
        }

        if (_orders.levelFinished(_frame.elapsedSeconds)) {
            endLevel();
        }
    }

    ActionResult RoundController::submitDish(const DishResult& dish) {
        ActionResult result;
        if (_state != State::Playing) {
            result.success = false;
            result.failure = Failure::Paused;
            result.message = "当前不在游戏中";
            return result;
        }

        const SubmitOutcome outcome = _orders.submit(dish);
        result.success = outcome.accepted;
        result.failure = outcome.failure;
        result.message = outcome.message;

        if (onDelivered) {
            onDelivered(outcome);
        }
        return result;
    }

}  // namespace kitchen