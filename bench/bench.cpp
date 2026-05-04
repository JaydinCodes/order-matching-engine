#include "matching_engine.hpp"

#include <chrono>
#include <iostream>
#include <random>

namespace {

double randomPrice(std::mt19937& rng) {
    std::uniform_int_distribution<int> ticks(-50, 50);
    return 100.0 + static_cast<double>(ticks(rng)) * 0.01;
}

} // namespace

int main() {
    constexpr int orderCount = 1'000'000;

    ome::MatchingEngine engine;
    std::mt19937 rng(12345);
    std::uniform_int_distribution<int> sideDist(0, 1);
    std::uniform_int_distribution<int> quantityDist(1, 10);

    const auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < orderCount; ++i) {
        ome::OrderRequest order;
        order.side = sideDist(rng) == 0 ? ome::Side::Buy : ome::Side::Sell;
        order.price = randomPrice(rng);
        order.quantity = quantityDist(rng);

        (void)engine.addOrder(order);
    }

    const auto end = std::chrono::steady_clock::now();
    const std::chrono::duration<double> elapsed = end - start;

    std::cout << "Orders: " << orderCount << '\n';
    std::cout << "Seconds: " << elapsed.count() << '\n';
    std::cout << "Orders/sec: " << static_cast<double>(orderCount) / elapsed.count() << '\n';
    std::cout << "Trades: " << engine.trades().size() << '\n';
    std::cout << "Bid levels: " << engine.orderBook().bidSnapshots().size() << '\n';
    std::cout << "Ask levels: " << engine.orderBook().askSnapshots().size() << '\n';
}
