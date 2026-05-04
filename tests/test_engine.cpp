#include "matching_engine.hpp"

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <limits>
#include <optional>
#include <string>

namespace {

using ome::MatchingEngine;
using ome::OrderId;
using ome::OrderRequest;
using ome::Price;
using ome::Quantity;
using ome::Side;

int failures = 0;

void fail(const std::string& message, int line) {
    ++failures;
    std::cerr << "  line " << line << ": " << message << '\n';
}

#define EXPECT_TRUE(value) \
    do { if (!(value)) fail("expected true: " #value, __LINE__); } while (false)

#define EXPECT_FALSE(value) \
    do { if ((value)) fail("expected false: " #value, __LINE__); } while (false)

template <typename Actual, typename Expected>
void expectEqual(const Actual& actual, const Expected& expected, const char* expression, int line) {
    if (!(actual == expected)) {
        fail(std::string(expression) + " expected " + std::to_string(expected) +
             " but got " + std::to_string(actual), line);
    }
}

#define EXPECT_EQ(actual, expected) \
    do { expectEqual((actual), (expected), #actual, __LINE__); } while (false)

void expectPrice(Price actual, Price expected, const char* expression, int line) {
    if (std::fabs(actual - expected) > 0.000001) {
        fail(std::string(expression) + " expected " + std::to_string(expected) +
             " but got " + std::to_string(actual), line);
    }
}

#define EXPECT_PRICE(actual, expected) \
    do { expectPrice((actual), (expected), #actual, __LINE__); } while (false)

OrderRequest request(Side side, Price price, Quantity quantity, std::optional<OrderId> id = std::nullopt) {
    OrderRequest order;
    order.id = id;
    order.side = side;
    order.type = "limit";
    order.price = price;
    order.quantity = quantity;
    return order;
}

void expectRejected(const OrderRequest& order, const std::string& expectedError) {
    MatchingEngine engine;
    const auto result = engine.addOrder(order);
    EXPECT_FALSE(result.accepted);
    if (result.error != expectedError) {
        fail("expected error '" + expectedError + "' but got '" + result.error + "'", __LINE__);
    }
    EXPECT_TRUE(engine.orderBook().empty());
    EXPECT_EQ(engine.trades().size(), std::size_t{0});
}

void buyOrderMatchesExistingSellOrder() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 100.0, 5, 1)).accepted);
    const auto result = engine.addOrder(request(Side::Buy, 101.0, 3, 2));

    EXPECT_TRUE(result.accepted);
    EXPECT_FALSE(result.resting);
    EXPECT_EQ(result.trades.size(), std::size_t{1});
    EXPECT_EQ(result.trades[0].buyOrderId, OrderId{2});
    EXPECT_EQ(result.trades[0].sellOrderId, OrderId{1});
    EXPECT_PRICE(result.trades[0].price, 100.0);
    EXPECT_EQ(result.trades[0].quantity, Quantity{3});

    const auto asks = engine.orderBook().askSnapshots();
    EXPECT_EQ(asks.size(), std::size_t{1});
    EXPECT_EQ(asks[0].totalQuantity, Quantity{2});
    EXPECT_EQ(asks[0].orders[0].id, OrderId{1});
    EXPECT_EQ(engine.orderBook().bidSnapshots().size(), std::size_t{0});
}

void sellOrderMatchesExistingBuyOrder() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Buy, 100.0, 5, 1)).accepted);
    const auto result = engine.addOrder(request(Side::Sell, 99.0, 5, 2));

    EXPECT_TRUE(result.accepted);
    EXPECT_FALSE(result.resting);
    EXPECT_EQ(result.trades.size(), std::size_t{1});
    EXPECT_EQ(result.trades[0].buyOrderId, OrderId{1});
    EXPECT_EQ(result.trades[0].sellOrderId, OrderId{2});
    EXPECT_PRICE(result.trades[0].price, 100.0);
    EXPECT_EQ(result.trades[0].quantity, Quantity{5});
    EXPECT_TRUE(engine.orderBook().empty());
}

void noMatchWhenPricesDoNotCross() {
    MatchingEngine engine;

    const auto buy = engine.addOrder(request(Side::Buy, 99.0, 5, 1));
    const auto sell = engine.addOrder(request(Side::Sell, 100.0, 5, 2));

    EXPECT_TRUE(buy.accepted);
    EXPECT_TRUE(sell.accepted);
    EXPECT_EQ(engine.trades().size(), std::size_t{0});
    EXPECT_EQ(engine.orderBook().bidSnapshots().size(), std::size_t{1});
    EXPECT_EQ(engine.orderBook().askSnapshots().size(), std::size_t{1});
}

void partialFillWhereIncomingOrderRemains() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 100.0, 5, 1)).accepted);
    const auto result = engine.addOrder(request(Side::Buy, 101.0, 8, 2));

    EXPECT_TRUE(result.accepted);
    EXPECT_TRUE(result.resting);
    EXPECT_EQ(result.restingQuantity, Quantity{3});
    EXPECT_EQ(engine.orderBook().askSnapshots().size(), std::size_t{0});

    const auto bids = engine.orderBook().bidSnapshots();
    EXPECT_EQ(bids.size(), std::size_t{1});
    EXPECT_PRICE(bids[0].price, 101.0);
    EXPECT_EQ(bids[0].orders[0].id, OrderId{2});
    EXPECT_EQ(bids[0].orders[0].remainingQuantity, Quantity{3});
}

void partialFillWhereRestingOrderRemains() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 100.0, 8, 1)).accepted);
    const auto result = engine.addOrder(request(Side::Buy, 101.0, 5, 2));

    EXPECT_TRUE(result.accepted);
    EXPECT_FALSE(result.resting);

    const auto asks = engine.orderBook().askSnapshots();
    EXPECT_EQ(asks.size(), std::size_t{1});
    EXPECT_EQ(asks[0].orders[0].id, OrderId{1});
    EXPECT_EQ(asks[0].orders[0].remainingQuantity, Quantity{3});
}

void ordersAtSamePriceFollowFifo() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 100.0, 2, 1)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 100.0, 2, 2)).accepted);
    const auto result = engine.addOrder(request(Side::Buy, 100.0, 3, 3));

    EXPECT_TRUE(result.accepted);
    EXPECT_EQ(result.trades.size(), std::size_t{2});
    EXPECT_EQ(result.trades[0].sellOrderId, OrderId{1});
    EXPECT_EQ(result.trades[0].quantity, Quantity{2});
    EXPECT_EQ(result.trades[1].sellOrderId, OrderId{2});
    EXPECT_EQ(result.trades[1].quantity, Quantity{1});

    const auto asks = engine.orderBook().askSnapshots();
    EXPECT_EQ(asks.size(), std::size_t{1});
    EXPECT_EQ(asks[0].orders[0].id, OrderId{2});
    EXPECT_EQ(asks[0].orders[0].remainingQuantity, Quantity{1});
}

void orderBookSortingIsCorrect() {
    MatchingEngine engine;

    EXPECT_TRUE(engine.addOrder(request(Side::Buy, 99.0, 1, 1)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Buy, 101.0, 1, 2)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Buy, 100.0, 1, 3)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 105.0, 1, 4)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 103.0, 1, 5)).accepted);
    EXPECT_TRUE(engine.addOrder(request(Side::Sell, 104.0, 1, 6)).accepted);

    const auto bids = engine.orderBook().bidSnapshots();
    const auto asks = engine.orderBook().askSnapshots();

    EXPECT_PRICE(bids[0].price, 101.0);
    EXPECT_PRICE(bids[1].price, 100.0);
    EXPECT_PRICE(bids[2].price, 99.0);
    EXPECT_PRICE(asks[0].price, 103.0);
    EXPECT_PRICE(asks[1].price, 104.0);
    EXPECT_PRICE(asks[2].price, 105.0);
}

void invalidOrdersAreRejected() {
    OrderRequest missingSide;
    missingSide.price = 100.0;
    missingSide.quantity = 1;
    expectRejected(missingSide, "missing side");

    auto unsupportedType = request(Side::Buy, 100.0, 1);
    unsupportedType.type = "market";
    expectRejected(unsupportedType, "unsupported order type");

    expectRejected(request(Side::Buy, 100.0, 1, 0), "invalid order id");
    expectRejected(request(Side::Buy, 0.0, 1), "invalid price");
    expectRejected(request(Side::Buy, -1.0, 1), "invalid price");
    expectRejected(request(Side::Buy, std::numeric_limits<double>::quiet_NaN(), 1), "invalid price");
    expectRejected(request(Side::Buy, 100.0, 0), "quantity must be positive");
    expectRejected(request(Side::Buy, 100.0, -1), "quantity must be positive");

    MatchingEngine engine;
    EXPECT_TRUE(engine.addOrder(request(Side::Buy, 99.0, 1, 77)).accepted);
    const auto duplicate = engine.addOrder(request(Side::Sell, 101.0, 1, 77));
    EXPECT_FALSE(duplicate.accepted);
    if (duplicate.error != "duplicate order id") {
        fail("expected duplicate order id error", __LINE__);
    }
}

void completedTradesAreRecordedCorrectly() {
    MatchingEngine engine;

    const auto resting = engine.addOrder(request(Side::Sell, 100.5, 4));
    const auto incoming = engine.addOrder(request(Side::Buy, 101.0, 4));

    EXPECT_TRUE(resting.accepted);
    EXPECT_TRUE(incoming.accepted);
    EXPECT_EQ(*resting.orderId, OrderId{1});
    EXPECT_EQ(*incoming.orderId, OrderId{2});
    EXPECT_EQ(engine.trades().size(), std::size_t{1});

    const auto& trade = engine.trades()[0];
    EXPECT_EQ(trade.id, ome::TradeId{1});
    EXPECT_EQ(trade.buyOrderId, OrderId{2});
    EXPECT_EQ(trade.sellOrderId, OrderId{1});
    EXPECT_PRICE(trade.price, 100.5);
    EXPECT_EQ(trade.quantity, Quantity{4});
    EXPECT_TRUE(trade.sequence > 0);
}

void run(const std::string& name, const std::function<void()>& test) {
    const int before = failures;
    std::cout << "Running: " << name << '\n';
    test();
    if (failures == before) {
        std::cout << "  passed\n";
    }
}

} // namespace

int main() {
    run("buy order matches existing sell order", buyOrderMatchesExistingSellOrder);
    run("sell order matches existing buy order", sellOrderMatchesExistingBuyOrder);
    run("no match when prices do not cross", noMatchWhenPricesDoNotCross);
    run("partial fill where incoming order remains", partialFillWhereIncomingOrderRemains);
    run("partial fill where resting order remains", partialFillWhereRestingOrderRemains);
    run("multiple orders at same price follow FIFO", ordersAtSamePriceFollowFifo);
    run("order book sorting is correct", orderBookSortingIsCorrect);
    run("invalid orders are rejected", invalidOrdersAreRejected);
    run("completed trades are recorded correctly", completedTradesAreRecordedCorrectly);

    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }

    std::cerr << failures << " test assertion(s) failed.\n";
    return 1;
}
