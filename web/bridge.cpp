// Web adapter for the existing ome::MatchingEngine. No matching logic is duplicated.
#include "matching_engine.hpp"
#include <cmath>
#include <sstream>
#include <string>
#include <utility>

namespace {
ome::MatchingEngine engine;
std::string response;
int acceptedOrders = 0;
constexpr int maxOrders = 1000;
constexpr int maxPriceCents = 100000000;
constexpr int maxQuantity = 1000000;
constexpr int maxOrderId = 1000000000;

const char* result(std::string json) {
    response = std::move(json);
    return response.c_str();
}
const char* reject(const char* message) {
    // All messages come from fixed strings in the adapter or existing engine.
    return result(std::string("{\"accepted\":false,\"error\":\"") + message + "\"}");
}
long long cents(ome::Price price) { return std::llround(price * 100.0); }
void levels(std::ostringstream& out, const std::vector<ome::BookLevelSnapshot>& book) {
    out << '[';
    bool firstLevel = true;
    for (const auto& level : book) {
        if (!firstLevel) out << ',';
        firstLevel = false;
        out << "{\"priceCents\":" << cents(level.price) << ",\"quantity\":" << level.totalQuantity << ",\"orders\":[";
        bool firstOrder = true;
        for (const auto& order : level.orders) {
            if (!firstOrder) out << ',';
            firstOrder = false;
            out << "{\"id\":" << order.id << ",\"quantity\":" << order.remainingQuantity
                << ",\"sequence\":" << order.sequence << '}';
        }
        out << "]}";
    }
    out << ']';
}
}

extern "C" {
void ome_reset() {
    engine = ome::MatchingEngine{};
    acceptedOrders = 0;
    response.clear();
}

// side: 0 = buy, 1 = sell; id: 0 = automatically assigned.
const char* ome_submit(int side, int priceCents, int quantity, int id) {
    if (side != 0 && side != 1) return reject("Invalid side.");
    if (priceCents <= 0 || priceCents > maxPriceCents) return reject("Price must be between 0.01 and 1,000,000.00.");
    if (quantity <= 0 || quantity > maxQuantity) return reject("Quantity must be a whole number from 1 to 1,000,000.");
    if (id < 0 || id > maxOrderId) return reject("Order ID must be between 1 and 1,000,000,000, or blank.");
    if (acceptedOrders >= maxOrders) return reject("Session limit reached. Reset the book to continue.");
    ome::OrderRequest request;
    request.side = side == 0 ? ome::Side::Buy : ome::Side::Sell;
    request.price = static_cast<double>(priceCents) / 100.0;
    request.quantity = quantity;
    if (id != 0) request.id = static_cast<ome::OrderId>(id);
    const auto added = engine.addOrder(request);
    if (!added.accepted) return reject(added.error.c_str());
    ++acceptedOrders;
    std::ostringstream out;
    out << "{\"accepted\":true,\"orderId\":" << *added.orderId
        << ",\"filled\":" << quantity - added.restingQuantity
        << ",\"resting\":" << added.restingQuantity
        << ",\"tradeCount\":" << added.trades.size() << '}';
    return result(out.str());
}

const char* ome_snapshot() {
    std::ostringstream out;
    out << "{\"acceptedOrders\":" << acceptedOrders << ",\"bids\":";
    levels(out, engine.orderBook().bidSnapshots());
    out << ",\"asks\":";
    levels(out, engine.orderBook().askSnapshots());
    out << ",\"trades\":[";
    bool first = true;
    for (const auto& trade : engine.trades()) {
        if (!first) out << ',';
        first = false;
        out << "{\"id\":" << trade.id << ",\"buyId\":" << trade.buyOrderId
            << ",\"sellId\":" << trade.sellOrderId << ",\"priceCents\":" << cents(trade.price)
            << ",\"quantity\":" << trade.quantity << ",\"sequence\":" << trade.sequence << '}';
    }
    out << "]}";
    return result(out.str());
}
}
