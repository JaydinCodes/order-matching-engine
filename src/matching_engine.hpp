#pragma once

#include "order_book.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace ome {

class MatchingEngine {
public:
    AddOrderResult addOrder(const OrderRequest& request) {
        AddOrderResult result;

        const auto validationError = validate(request);
        if (validationError.has_value()) {
            result.error = *validationError;
            return result;
        }

        const OrderId orderId = request.id.has_value() ? *request.id : nextGeneratedOrderId();
        if (knownOrderIds_.find(orderId) != knownOrderIds_.end()) {
            result.error = "duplicate order id";
            return result;
        }

        if (request.id.has_value() &&
            *request.id >= nextOrderId_ &&
            *request.id < std::numeric_limits<OrderId>::max()) {
            nextOrderId_ = *request.id + 1;
        }

        knownOrderIds_.insert(orderId);

        Order incoming{
            orderId,
            *request.side,
            OrderType::Limit,
            request.price,
            request.quantity,
            nextSequence_++
        };

        const std::size_t firstNewTrade = trades_.size();

        if (incoming.side == Side::Buy) {
            matchBuy(incoming);
        } else {
            matchSell(incoming);
        }

        result.accepted = true;
        result.orderId = orderId;
        result.resting = incoming.remainingQuantity > 0;
        result.restingQuantity = incoming.remainingQuantity;
        result.trades.assign(trades_.begin() + static_cast<std::ptrdiff_t>(firstNewTrade), trades_.end());
        return result;
    }

    const OrderBook& orderBook() const {
        return orderBook_;
    }

    const std::vector<Trade>& trades() const {
        return trades_;
    }

private:
    std::optional<std::string> validate(const OrderRequest& request) const {
        if (!request.side.has_value()) {
            return "missing side";
        }

        if (!isLimitOrder(request.type)) {
            return "unsupported order type";
        }

        if (request.id.has_value() && *request.id == 0) {
            return "invalid order id";
        }

        if (!std::isfinite(request.price) || request.price <= 0.0) {
            return "invalid price";
        }

        if (request.quantity <= 0) {
            return "quantity must be positive";
        }

        return std::nullopt;
    }

    OrderId nextGeneratedOrderId() {
        while (knownOrderIds_.find(nextOrderId_) != knownOrderIds_.end()) {
            ++nextOrderId_;
        }
        return nextOrderId_++;
    }

    void matchBuy(Order& incoming) {
        auto& asks = orderBook_.mutableAsks();

        while (incoming.remainingQuantity > 0 && !asks.empty()) {
            auto bestAsk = asks.begin();
            if (bestAsk->first > incoming.price) {
                break;
            }

            auto& level = bestAsk->second;
            while (incoming.remainingQuantity > 0 && !level.orders.empty()) {
                auto restingIt = level.orders.begin();
                Order& resting = *restingIt;
                const Quantity fillQuantity = std::min(incoming.remainingQuantity, resting.remainingQuantity);

                resting.remainingQuantity -= fillQuantity;
                incoming.remainingQuantity -= fillQuantity;
                level.totalQuantity -= fillQuantity;

                trades_.push_back(makeTrade(incoming.id, resting.id, resting.price, fillQuantity));

                if (resting.remainingQuantity == 0) {
                    level.orders.erase(restingIt);
                }
            }

            if (level.orders.empty()) {
                asks.erase(bestAsk);
            }
        }

        if (incoming.remainingQuantity > 0) {
            orderBook_.add(incoming);
        }
    }

    void matchSell(Order& incoming) {
        auto& bids = orderBook_.mutableBids();

        while (incoming.remainingQuantity > 0 && !bids.empty()) {
            auto bestBid = bids.begin();
            if (bestBid->first < incoming.price) {
                break;
            }

            auto& level = bestBid->second;
            while (incoming.remainingQuantity > 0 && !level.orders.empty()) {
                auto restingIt = level.orders.begin();
                Order& resting = *restingIt;
                const Quantity fillQuantity = std::min(incoming.remainingQuantity, resting.remainingQuantity);

                resting.remainingQuantity -= fillQuantity;
                incoming.remainingQuantity -= fillQuantity;
                level.totalQuantity -= fillQuantity;

                trades_.push_back(makeTrade(resting.id, incoming.id, resting.price, fillQuantity));

                if (resting.remainingQuantity == 0) {
                    level.orders.erase(restingIt);
                }
            }

            if (level.orders.empty()) {
                bids.erase(bestBid);
            }
        }

        if (incoming.remainingQuantity > 0) {
            orderBook_.add(incoming);
        }
    }

    Trade makeTrade(OrderId buyOrderId, OrderId sellOrderId, Price price, Quantity quantity) {
        return Trade{
            nextTradeId_++,
            buyOrderId,
            sellOrderId,
            price,
            quantity,
            nextSequence_++
        };
    }

    OrderBook orderBook_;
    std::vector<Trade> trades_;
    std::unordered_set<OrderId> knownOrderIds_;
    OrderId nextOrderId_ = 1;
    TradeId nextTradeId_ = 1;
    Sequence nextSequence_ = 1;
};

} // namespace ome
