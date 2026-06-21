#include "RiskManager.h"

namespace mt5demo {

RiskManager::RiskManager(const Config& config) : m_config(config) {}

bool RiskManager::daily_loss_limit_breached() const {
    return m_state.daily_realized_pnl <= -m_config.max_daily_loss;
}

RiskManager::RiskCheckResult RiskManager::check(const TradeRequest& request) const {
    RiskCheckResult result{false, false, 0.0, ""};

    if (daily_loss_limit_breached()) {
        result.reason = "daily loss limit reached";
        return result;
    }

    if (m_state.total_open_trades >= m_config.max_open_trades) {
        result.reason = "max open trades reached";
        return result;
    }

    double current_exposure = 0.0;
    auto it = m_state.exposure_per_symbol.find(request.symbol);
    if (it != m_state.exposure_per_symbol.end()) current_exposure = it->second;

    double remaining = m_config.max_exposure_per_symbol - current_exposure;
    if (remaining <= 0.0) {
        result.reason = "symbol exposure limit reached";
        return result;
    }

    if (request.volume <= remaining) {
        result.approved = true;
        result.modified = false;
        result.allowed_volume = request.volume;
    } else {
        result.approved = true;
        result.modified = true;
        result.allowed_volume = remaining;
        result.reason = "volume reduced to stay within symbol exposure limit";
    }

    return result;
}

void RiskManager::register_trade(const std::string& symbol, double volume) {
    m_state.exposure_per_symbol[symbol] += volume;
    m_state.total_open_trades += 1;
}

void RiskManager::simulate_pnl_event(double pnl) {
    m_state.daily_realized_pnl += pnl;
}

} // namespace mt5demo
