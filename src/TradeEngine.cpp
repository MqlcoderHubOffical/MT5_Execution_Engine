#include "TradeEngine.h"

#include <sstream>
#include <ctime>
#include <iomanip>

namespace mt5demo {

TradeEngine::TradeEngine(const Config& config, RiskManager& risk_manager, Logger& logger)
    : m_config(config), m_risk_manager(risk_manager), m_logger(logger) {}

bool TradeEngine::check_symbol(const std::string& symbol, std::string& reason) const {
    if (m_config.is_symbol_blocked(symbol)) {
        reason = symbol + " is on the blocked symbol list";
        return false;
    }
    if (!m_config.is_symbol_allowed(symbol)) {
        reason = symbol + " is not on the allowed symbol list";
        return false;
    }
    return true;
}

bool TradeEngine::check_lot_size(double volume, std::string& reason) const {
    if (volume > m_config.max_lot) {
        std::ostringstream oss;
        oss << "volume " << volume << " exceeds max_lot " << m_config.max_lot;
        reason = oss.str();
        return false;
    }
    return true;
}

bool TradeEngine::check_spread(const std::string& symbol, std::string& reason) const {
    int spread = m_config.spread_for_symbol(symbol);
    if (spread > m_config.max_spread_points) {
        std::ostringstream oss;
        oss << "spread " << spread << "pts exceeds max_spread_points "
            << m_config.max_spread_points;
        reason = oss.str();
        return false;
    }
    return true;
}

bool TradeEngine::check_trading_hours(std::string& reason) const {
    // Demo-grade check: compares current local "HH:MM" against the
    // configured trading window. A real plugin would use the broker's
    // server time / session calendar instead of the local clock.
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now_time);
#else
    localtime_r(&now_time, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%H:%M");
    std::string current = oss.str();

    if (current < m_config.trading_start || current > m_config.trading_end) {
        reason = "outside trading hours (" + m_config.trading_start + "-" +
                 m_config.trading_end + ")";
        return false;
    }
    return true;
}

Decision TradeEngine::process(const TradeRequest& request) {
    m_logger.log_order_received(request.client_id, request.symbol,
                                 to_string(request.order_type), request.volume,
                                 request.price);

    std::string reason;

    if (!check_symbol(request.symbol, reason) ||
        !check_lot_size(request.volume, reason) ||
        !check_spread(request.symbol, reason) ||
        !check_trading_hours(reason)) {
        m_logger.log_rule_check(false, reason);
        m_logger.log_decision(to_string(DecisionType::REJECTED), reason);
        return Decision{DecisionType::REJECTED, reason, 0.0};
    }

    m_logger.log_rule_check(true, "symbol OK, lot size OK, spread OK, trading hours OK");

    RiskManager::RiskCheckResult risk = m_risk_manager.check(request);

    if (!risk.approved) {
        m_logger.log_decision(to_string(DecisionType::REJECTED), risk.reason);
        return Decision{DecisionType::REJECTED, risk.reason, 0.0};
    }

    m_risk_manager.register_trade(request.symbol, risk.allowed_volume);

    if (risk.modified) {
        m_logger.log_decision(to_string(DecisionType::MODIFIED), risk.reason);
        return Decision{DecisionType::MODIFIED, risk.reason, risk.allowed_volume};
    }

    m_logger.log_decision(to_string(DecisionType::APPROVED), "");
    return Decision{DecisionType::APPROVED, "", risk.allowed_volume};
}

} // namespace mt5demo
