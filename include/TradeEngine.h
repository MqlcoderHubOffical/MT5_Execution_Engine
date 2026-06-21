#pragma once

#include "TradeRequest.h"
#include "Decision.h"
#include "Config.h"
#include "RiskManager.h"
#include "Logger.h"

namespace mt5demo {

// The execution rules layer. This is the piece a broker's "Execution
// Rules Plugin" centers on: every incoming order is run through a chain
// of independent checks before risk is evaluated and a final decision
// (APPROVE / REJECT / MODIFY) is produced.
class TradeEngine {
public:
    TradeEngine(const Config& config, RiskManager& risk_manager, Logger& logger);

    Decision process(const TradeRequest& request);

private:
    const Config& m_config;
    RiskManager& m_risk_manager;
    Logger& m_logger;

    bool check_symbol(const std::string& symbol, std::string& reason) const;
    bool check_lot_size(double volume, std::string& reason) const;
    bool check_spread(const std::string& symbol, std::string& reason) const;
    bool check_trading_hours(std::string& reason) const;
};

} // namespace mt5demo
