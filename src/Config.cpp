#include "Config.h"
#include "Json.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <algorithm>

namespace mt5demo {

namespace {
std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Config: could not open file '" + path + "'");
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
} // namespace

Config Config::load_from_file(const std::string& path) {
    Config config;
    std::string raw = read_file(path);
    JsonValue root = JsonParser::parse(raw);

    config.max_lot = root["max_lot"].as_double(config.max_lot);
    config.max_spread_points = root["max_spread_points"].as_int(config.max_spread_points);
    config.max_leverage = root["max_leverage"].as_int(config.max_leverage);
    config.max_daily_loss = root["max_daily_loss"].as_double(config.max_daily_loss);
    config.max_exposure_per_symbol =
        root["max_exposure_per_symbol"].as_double(config.max_exposure_per_symbol);
    config.max_open_trades = root["max_open_trades"].as_int(config.max_open_trades);

    if (root["allowed_symbols"].is_array()) {
        for (const auto& item : root["allowed_symbols"].array_value) {
            config.allowed_symbols.push_back(item.as_string());
        }
    }
    if (root["blocked_symbols"].is_array()) {
        for (const auto& item : root["blocked_symbols"].array_value) {
            config.blocked_symbols.push_back(item.as_string());
        }
    }

    const JsonValue& hours = root["trading_hours"];
    if (hours.is_object()) {
        config.trading_start = hours["start"].as_string(config.trading_start);
        config.trading_end = hours["end"].as_string(config.trading_end);
    }

    const JsonValue& spreads = root["simulated_spreads"];
    if (spreads.is_object()) {
        for (const auto& [symbol, value] : spreads.object_value) {
            config.simulated_spreads[symbol] = value.as_int(config.max_spread_points);
        }
    }

    return config;
}

bool Config::is_symbol_allowed(const std::string& symbol) const {
    if (allowed_symbols.empty()) return true; // no whitelist configured -> allow all
    return std::find(allowed_symbols.begin(), allowed_symbols.end(), symbol) !=
           allowed_symbols.end();
}

bool Config::is_symbol_blocked(const std::string& symbol) const {
    return std::find(blocked_symbols.begin(), blocked_symbols.end(), symbol) !=
           blocked_symbols.end();
}

int Config::spread_for_symbol(const std::string& symbol) const {
    auto it = simulated_spreads.find(symbol);
    if (it != simulated_spreads.end()) return it->second;
    return max_spread_points; // default: assume right at the limit if unknown
}

} // namespace mt5demo
