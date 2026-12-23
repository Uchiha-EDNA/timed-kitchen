#include "order/Order.h"

#include <algorithm>

namespace kitchen {

    Order::Order(int id, const OrderRecipeDef& recipe, double limitSeconds)
        : _id(id),
        _recipe(recipe),
        _limit(limitSeconds > 0.0 ? limitSeconds : 1.0),
        _remaining(_limit) {
    }

    double Order::ratio() const {
        return _limit > 0.0 ? _remaining / _limit : 0.0;
    }

    void Order::tick(double dt) {
        if (!isActive() || dt <= 0.0) {
            return;
        }
        _remaining = std::max(0.0, _remaining - dt);
    }

    bool Order::matches(const std::string& recipeId) const {
        return isActive() && _recipe.id == recipeId;
    }

    void Order::complete() {
        if (isActive()) {
            _state = OrderState::Completed;
        }
    }

    void Order::fail(const std::string& reason) {
        if (isActive()) {
            _state = OrderState::Failed;
            _failReason = reason;
        }
    }

}  // namespace kitchen