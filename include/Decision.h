#pragma once

#include <string>

namespace mt5demo {

enum class DecisionType { APPROVED, REJECTED, MODIFIED };

inline std::string to_string(DecisionType type) {
    switch (type) {
        case DecisionType::APPROVED: return "APPROVED";
        case DecisionType::REJECTED: return "REJECTED";
        case DecisionType::MODIFIED: return "MODIFIED";
    }
    return "UNKNOWN";
}

// Outcome returned by the engine for every processed TradeRequest.
// approved_volume differs from the requested volume only when type == MODIFIED.
struct Decision {
    DecisionType type;
    std::string reason;
    double approved_volume;
};

} // namespace mt5demo
