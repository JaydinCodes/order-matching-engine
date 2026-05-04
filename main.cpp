#include "matching_engine.hpp"

#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

using ome::AddOrderResult;
using ome::BookLevelSnapshot;
using ome::MatchingEngine;
using ome::OrderId;
using ome::OrderRequest;
using ome::Price;
using ome::Quantity;
using ome::Side;
using ome::Trade;

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

template <typename T>
std::optional<T> parseNumber(const std::string& text) {
    std::istringstream stream(text);
    T value{};
    stream >> value;
    if (!stream) return std::nullopt;

    stream >> std::ws;
    if (!stream.eof()) return std::nullopt;

    return value;
}

std::string formatPrice(Price price) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << price;
    return out.str();
}

void printTrade(const Trade& trade) {
    std::cout << "  #" << trade.id
              << " buy=" << trade.buyOrderId
              << " sell=" << trade.sellOrderId
              << " qty=" << trade.quantity
              << " price=" << formatPrice(trade.price)
              << " seq=" << trade.sequence << '\n';
}

void printAddOrderResult(const AddOrderResult& result) {
    if (!result.accepted) {
        std::cout << "Rejected: " << result.error << "\n\n";
        return;
    }

    std::cout << "Accepted order #" << *result.orderId << ".\n";

    if (!result.trades.empty()) {
        std::cout << "Trades:\n";
        for (const auto& trade : result.trades) {
            printTrade(trade);
        }
    } else {
        std::cout << "No trades generated.\n";
    }

    if (result.resting) {
        std::cout << "Remaining quantity resting in book: " << result.restingQuantity << "\n\n";
    } else {
        std::cout << "Order fully filled.\n\n";
    }
}

void addOrderFlow(MatchingEngine& engine, Side side) {
    OrderRequest request;
    request.side = side;

    const std::string idText = readLine("Order ID [auto]: ");
    if (!idText.empty()) {
        auto id = parseNumber<long long>(idText);
        if (!id.has_value() || *id <= 0) {
            std::cout << "Invalid order ID.\n\n";
            return;
        }
        request.id = static_cast<OrderId>(*id);
    }

    const std::string typeText = readLine("Order type [limit]: ");
    request.type = typeText.empty() ? "limit" : typeText;

    const auto price = parseNumber<Price>(readLine("Limit price: "));
    if (!price.has_value()) {
        std::cout << "Invalid price.\n\n";
        return;
    }
    request.price = *price;

    const auto quantity = parseNumber<Quantity>(readLine("Quantity: "));
    if (!quantity.has_value()) {
        std::cout << "Invalid quantity.\n\n";
        return;
    }
    request.quantity = *quantity;

    printAddOrderResult(engine.addOrder(request));
}

void printLevels(const std::string& title, const std::vector<BookLevelSnapshot>& levels) {
    std::cout << title << '\n';
    if (levels.empty()) {
        std::cout << "  (empty)\n";
        return;
    }

    std::cout << "  " << std::left
              << std::setw(12) << "Price"
              << std::setw(12) << "Total Qty"
              << "FIFO orders\n";

    for (const auto& level : levels) {
        std::cout << "  " << std::left
                  << std::setw(12) << formatPrice(level.price)
                  << std::setw(12) << level.totalQuantity;

        for (const auto& order : level.orders) {
            std::cout << "#" << order.id
                      << "(qty=" << order.remainingQuantity
                      << ",seq=" << order.sequence << ") ";
        }
        std::cout << '\n';
    }
}

void printOrderBook(const MatchingEngine& engine) {
    std::cout << "\nOrder book\n";
    printLevels("SELLS - lowest price first", engine.orderBook().askSnapshots());
    printLevels("BUYS  - highest price first", engine.orderBook().bidSnapshots());
    std::cout << '\n';
}

void printTrades(const MatchingEngine& engine) {
    std::cout << "\nCompleted trades\n";
    if (engine.trades().empty()) {
        std::cout << "  (none)\n\n";
        return;
    }

    for (const auto& trade : engine.trades()) {
        printTrade(trade);
    }
    std::cout << '\n';
}

void printMenu() {
    std::cout << "Order Matching Engine\n"
              << "1. Add buy order\n"
              << "2. Add sell order\n"
              << "3. View order book\n"
              << "4. View trades\n"
              << "5. Exit\n";
}

} // namespace

int main() {
    MatchingEngine engine;

    while (true) {
        printMenu();
        const std::string choice = readLine("Choose an option: ");
        std::cout << '\n';

        if (choice == "1") {
            addOrderFlow(engine, Side::Buy);
        } else if (choice == "2") {
            addOrderFlow(engine, Side::Sell);
        } else if (choice == "3") {
            printOrderBook(engine);
        } else if (choice == "4") {
            printTrades(engine);
        } else if (choice == "5") {
            std::cout << "Goodbye.\n";
            break;
        } else {
            std::cout << "Unknown option.\n\n";
        }
    }

    return 0;
}
