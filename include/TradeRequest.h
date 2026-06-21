#pragma once

#include <string>
#include <chrono>

namespace mt5demo {

enum class OrderType { BUY, SELL };

inline std::string to_string(OrderType type) {
    return type == OrderType::BUY ? "BUY" : "SELL";
}

// Represents an incoming order, analogous to a trade request a real
// MT5 Manager API plugin would receive via the Manager/Plugin Interface
// (e.g. through a CManagerAPI / IMTRequest-style callback).
struct TradeRequest {
    int client_id;
    std::string symbol;
    OrderType order_type;
    double volume;   // in lots
    double price;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace mt5demo
