#pragma once

#include <string>
#include <map>

#include "TradeRequest.h"
#include "Config.h"

namespace mt5demo {

// Tracks live broker-side risk state across the whole simulated session:
// per-symbol exposure, total open trades, and daily realized P/L.
struct RiskState {
    std::map<std::string, double> exposure_per_symbol;
    int total_open_trades = 0;
    double daily_realized_pnl = 0.0; // negative = net loss for the day
};

class RiskManager {
public:
    struct RiskCheckResult {
        bool approved;
        bool modified;
        double allowed_volume;
        std::string reason;
    };

    explicit RiskManager(const Config& config);

    // Evaluates a request against exposure / open-trade / daily-loss limits.
    // Does NOT mutate state -- call register_trade() after a final decision.
    RiskCheckResult check(const TradeRequest& request) const;

    void register_trade(const std::string& symbol, double volume);

    // Demo-only: simulates a closed trade's P/L impact so the daily loss
    // limit can actually be exercised during the simulation run.
    void simulate_pnl_event(double pnl);

    bool daily_loss_limit_breached() const;
    const RiskState& state() const { return m_state; }

private:
    const Config& m_config;
    RiskState m_state;
};

} // namespace mt5demo
