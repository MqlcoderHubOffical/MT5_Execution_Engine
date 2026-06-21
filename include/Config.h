#pragma once

#include <string>
#include <vector>
#include <map>

namespace mt5demo {

// Mirrors a typical broker-side rule configuration: the kind of values a
// real Manager API plugin would load on startup (and often hot-reload)
// to control execution behaviour without recompiling.
struct Config {
    double max_lot = 5.0;
    int max_spread_points = 20;
    int max_leverage = 500;
    double max_daily_loss = 1000.0;
    double max_exposure_per_symbol = 10.0;
    int max_open_trades = 50;

    std::vector<std::string> allowed_symbols;
    std::vector<std::string> blocked_symbols;

    std::string trading_start = "00:00";
    std::string trading_end = "23:59";

    std::map<std::string, int> simulated_spreads;

    static Config load_from_file(const std::string& path);

    bool is_symbol_allowed(const std::string& symbol) const;
    bool is_symbol_blocked(const std::string& symbol) const;
    int spread_for_symbol(const std::string& symbol) const;
};

} // namespace mt5demo
