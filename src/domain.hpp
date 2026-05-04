#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ome {

using OrderId = std::uint64_t;
using TradeId = std::uint64_t;
using Sequence = std::uint64_t;
using Quantity = long long;
using Price = double;

enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit
};

struct OrderRequest {
    std::optional<OrderId> id;
    std::optional<Side> side;
    std::string type = "limit";
    Price price = 0.0;
    Quantity quantity = 0;
};

struct Order {
    OrderId id = 0;
    Side side = Side::Buy;
    OrderType type = OrderType::Limit;
    Price price = 0.0;
    Quantity remainingQuantity = 0;
    Sequence sequence = 0;
};

struct Trade {
    TradeId id = 0;
    OrderId buyOrderId = 0;
    OrderId sellOrderId = 0;
    Price price = 0.0;
    Quantity quantity = 0;
    Sequence sequence = 0;
};

struct AddOrderResult {
    bool accepted = false;
    std::optional<OrderId> orderId;
    std::vector<Trade> trades;
    std::string error;
    bool resting = false;
    Quantity restingQuantity = 0;
};

inline std::string normalizedToken(std::string_view value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
        value.remove_prefix(1);
    }
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.remove_suffix(1);
    }

    std::string out(value);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

inline std::optional<Side> parseSide(std::string_view value) {
    const std::string normalized = normalizedToken(value);
    if (normalized == "buy" || normalized == "b") return Side::Buy;
    if (normalized == "sell" || normalized == "s") return Side::Sell;
    return std::nullopt;
}

inline bool isLimitOrder(std::string_view value) {
    return normalizedToken(value) == "limit";
}

inline const char* toString(Side side) {
    return side == Side::Buy ? "buy" : "sell";
}

} // namespace ome
