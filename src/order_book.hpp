#pragma once

#include "domain.hpp"

#include <functional>
#include <list>
#include <map>
#include <vector>

namespace ome {

struct PriceLevel {
    std::list<Order> orders;
    Quantity totalQuantity = 0;
};

using AskLevels = std::map<Price, PriceLevel>;
using BidLevels = std::map<Price, PriceLevel, std::greater<Price>>;

struct BookLevelSnapshot {
    Price price = 0.0;
    Quantity totalQuantity = 0;
    std::vector<Order> orders;
};

class OrderBook {
public:
    void add(Order order) {
        auto& levels = order.side == Side::Buy ? bids_[order.price] : asks_[order.price];
        levels.totalQuantity += order.remainingQuantity;
        levels.orders.push_back(order);
    }

    const BidLevels& bids() const { return bids_; }
    const AskLevels& asks() const { return asks_; }
    BidLevels& mutableBids() { return bids_; }
    AskLevels& mutableAsks() { return asks_; }

    bool empty() const {
        return bids_.empty() && asks_.empty();
    }

    bool containsOrder(OrderId id) const {
        for (const auto& [_, level] : bids_) {
            for (const auto& order : level.orders) {
                if (order.id == id) return true;
            }
        }

        for (const auto& [_, level] : asks_) {
            for (const auto& order : level.orders) {
                if (order.id == id) return true;
            }
        }

        return false;
    }

    std::vector<BookLevelSnapshot> bidSnapshots() const {
        return snapshotsFrom(bids_);
    }

    std::vector<BookLevelSnapshot> askSnapshots() const {
        return snapshotsFrom(asks_);
    }

private:
    template <typename Levels>
    static std::vector<BookLevelSnapshot> snapshotsFrom(const Levels& levels) {
        std::vector<BookLevelSnapshot> snapshots;
        snapshots.reserve(levels.size());

        for (const auto& [price, level] : levels) {
            snapshots.push_back(BookLevelSnapshot{
                price,
                level.totalQuantity,
                std::vector<Order>(level.orders.begin(), level.orders.end())
            });
        }

        return snapshots;
    }

    BidLevels bids_;
    AskLevels asks_;
};

} // namespace ome
