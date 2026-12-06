#include "order/OrdersHUD.h"

#include <algorithm>
#include <vector>

#include "order/Order.h"
#include "order/ResultLayer.h"
#include "order/RoundController.h"

USING_NS_CC;

namespace kitchen {
    namespace {

        const char* kFont = "Microsoft YaHei";
        const float kCardWidth = 236.0f;
        const float kCardHeight = 84.0f;
        const float kCardGap = 92.0f;

    }  // namespace

    bool OrdersHUD::init() {
        if (!Layer::init()) {
            return false;
        }

        const Size size = Director::getInstance()->getVisibleSize();

        _scoreLabel = Label::createWithSystemFont("分数 0", kFont, 22);
        _scoreLabel->setAnchorPoint(Vec2(0.0f, 1.0f));
        _scoreLabel->setPosition(Vec2(20.0f, size.height - 20.0f));
        addChild(_scoreLabel, 10);

        _timeLabel = Label::createWithSystemFont("剩余 0 s", kFont, 22);
        _timeLabel->setAnchorPoint(Vec2(0.5f, 1.0f));
        _timeLabel->setPosition(Vec2(size.width * 0.5f, size.height - 20.0f));
        addChild(_timeLabel, 10);

        _toast = Label::createWithSystemFont("", kFont, 24);
        _toast->setPosition(Vec2(size.width * 0.5f, size.height * 0.22f));
        _toast->setOpacity(0);
        addChild(_toast, 20);

        scheduleUpdate();
        return true;
    }

    void OrdersHUD::bind(RoundController* controller) {
        _controller = controller;
        if (_controller == nullptr) {
            return;
        }

        _controller->orders().onOrderSpawned = [this](const Order& order) {
            showToast("新订单：" + order.recipe().name);
            };
        _controller->orders().onOrderCompleted = [this](const Order& order) {
            (void)order;
            };
        _controller->orders().onOrderFailed = [this](const Order& order) {
            showToast("订单超时：" + order.recipe().name);
            };
        _controller->onDelivered = [this](const SubmitOutcome& outcome) {
            showToast(outcome.message);
            };
        _controller->onLevelEnded = [this](int score, bool passed) {
            (void)score;
            (void)passed;
            if (_resultShown) {
                return;
            }
            _resultShown = true;
            auto* result = ResultLayer::create(_controller);
            if (result != nullptr && getParent() != nullptr) {
                getParent()->addChild(result, 1200);
            }
            };
    }

    void OrdersHUD::update(float dt) {
        if (_controller == nullptr) {
            return;
        }

        if (_toastLeft > 0.0f) {
            _toastLeft -= dt;
            if (_toastLeft <= 0.0f) {
                _toast->setOpacity(0);
                _toast->stopAllActions();
            }
        }

        const auto active = _controller->orders().activeOrders();

        // 1) 删掉已经结束的卡片
        for (auto it = _cards.begin(); it != _cards.end();) {
            bool stillThere = false;
            for (const Order* order : active) {
                if (order->id() == it->first) {
                    stillThere = true;
                    break;
                }
            }
            if (!stillThere) {
                it->second.root->removeFromParent();
                it = _cards.erase(it);
            }
            else {
                ++it;
            }
        }

        // 2) 补上新卡片、刷新旧卡片
        int index = 0;
        for (const Order* order : active) {
            auto it = _cards.find(order->id());
            if (it == _cards.end()) {
                CardWidgets card = createCard(*order);
                it = _cards.insert(std::make_pair(order->id(), card)).first;
            }
            placeCard(it->second, index);
            refreshCard(it->second, *order);
            ++index;
        }

        updateStatus();
    }

    OrdersHUD::CardWidgets OrdersHUD::createCard(const Order& order) {
        CardWidgets card;

        card.root = Node::create();

        auto* bg = LayerColor::create(Color4B(28, 34, 48, 220), kCardWidth, kCardHeight);
        bg->setPosition(Vec2(-kCardWidth * 0.5f, -kCardHeight * 0.5f));
        card.root->addChild(bg, 0);

        auto* name = Label::createWithSystemFont(order.recipe().name, kFont, 20);
        name->setAnchorPoint(Vec2(0.0f, 0.5f));
        name->setPosition(Vec2(-kCardWidth * 0.5f + 12.0f, kCardHeight * 0.5f - 20.0f));
        card.root->addChild(name, 1);

        auto* steps = Label::createWithSystemFont(order.recipe().steps, kFont, 13);
        steps->setColor(Color3B(180, 188, 200));
        steps->setAnchorPoint(Vec2(0.0f, 0.5f));
        steps->setPosition(Vec2(-kCardWidth * 0.5f + 12.0f, kCardHeight * 0.5f - 44.0f));
        card.root->addChild(steps, 1);

        card.timeLabel = Label::createWithSystemFont("0.0 s", kFont, 16);
        card.timeLabel->setAnchorPoint(Vec2(1.0f, 0.5f));
        card.timeLabel->setPosition(Vec2(kCardWidth * 0.5f - 12.0f, kCardHeight * 0.5f - 20.0f));
        card.root->addChild(card.timeLabel, 1);

        card.bar = LayerColor::create(Color4B(110, 200, 140, 255), kCardWidth - 24.0f, 5.0f);
        card.bar->setPosition(Vec2(-kCardWidth * 0.5f + 12.0f, -kCardHeight * 0.5f + 10.0f));
        card.root->addChild(card.bar, 1);

        addChild(card.root, 5);
        return card;
    }

    void OrdersHUD::placeCard(CardWidgets& card, int index) {
        const Size size = Director::getInstance()->getVisibleSize();
        card.root->setPosition(Vec2(size.width - 140.0f, size.height - 110.0f - index * kCardGap));
    }

    void OrdersHUD::refreshCard(CardWidgets& card, const Order& order) {
        const float ratio = static_cast<float>(order.ratio());

        card.timeLabel->setString(StringUtils::format("%.1f s", order.remaining()));

        if (card.bar != nullptr) {
            card.bar->setScaleX(ratio > 0.0f ? ratio : 0.0f);
            card.bar->setColor(ratio < 0.3f ? Color3B(230, 90, 90) : Color3B(110, 200, 140));
        }
        if (card.timeLabel != nullptr) {
            card.timeLabel->setColor(ratio < 0.3f ? Color3B(235, 110, 110) : Color3B(220, 226, 235));
        }
    }

    void OrdersHUD::updateStatus() {
        const auto& orders = _controller->orders();
        const LevelDef& level = orders.level();

        if (_scoreLabel != nullptr) {
            _scoreLabel->setString(StringUtils::format("分数 %d / 目标 %d", orders.score(), level.targetScore));
        }
        if (_timeLabel != nullptr) {
            const double left = orders.levelRemaining(_controller->frame().elapsedSeconds);
            _timeLabel->setString(StringUtils::format("关卡剩余 %.0f s", left));
            _timeLabel->setColor(left < 20.0 ? Color3B(235, 110, 110) : Color3B(220, 226, 235));
        }
    }

    void OrdersHUD::showToast(const std::string& text) {
        if (_toast == nullptr || text.empty()) {
            return;
        }
        _toast->stopAllActions();
        _toast->setString(text);
        _toast->setOpacity(0);
        _toast->runAction(Sequence::create(FadeIn::create(0.15f), DelayTime::create(1.2f),
            FadeOut::create(0.35f), nullptr));
        _toastLeft = 1.7f;
    }

}  // namespace kitchen