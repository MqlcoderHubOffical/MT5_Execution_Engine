#include <iostream>
#include <iomanip>
#include <random>
#include <vector>
#include <map>

#include "Config.h"
#include "Logger.h"
#include "RiskManager.h"
#include "TradeEngine.h"
#include "TradeRequest.h"
#include "Decision.h"

using namespace mt5demo;

namespace {

TradeRequest make_request(int client_id, const std::string& symbol, OrderType type,
                           double volume, double price) {
    TradeRequest request;
    request.client_id = client_id;
    request.symbol = symbol;
    request.order_type = type;
    request.volume = volume;
    request.price = price;
    request.timestamp = std::chrono::system_clock::now();
    return request;
}

} // namespace

int main() {
    const std::string config_path = "config.json";
    const std::string log_path = "logs.txt";

    Config config;
    try {
        config = Config::load_from_file(config_path);
    } catch (const std::exception& ex) {
        std::cerr << "Failed to load " << config_path << ": " << ex.what() << std::endl;
        return 1;
    }

    Logger logger(log_path);
    RiskManager risk_manager(config);
    TradeEngine engine(config, risk_manager, logger);

    logger.log("=== MT5 Execution Rules Engine (Demo) starting ===");
    logger.log("Config: max_lot=" + std::to_string(config.max_lot) +
               " max_spread_points=" + std::to_string(config.max_spread_points) +
               " max_daily_loss=" + std::to_string(config.max_daily_loss) +
               " max_exposure_per_symbol=" + std::to_string(config.max_exposure_per_symbol) +
               " max_open_trades=" + std::to_string(config.max_open_trades));

    // Symbol pool deliberately includes one symbol NOT on the allowed
    // list (BTCUSD) and the configured blocked symbol, so the demo run
    // actually exercises every decision branch.
    std::vector<std::string> symbol_pool = config.allowed_symbols;
    symbol_pool.push_back("BTCUSD");
    for (const auto& blocked : config.blocked_symbols) symbol_pool.push_back(blocked);

    std::mt19937 rng(42); // fixed seed -> reproducible demo output
    std::uniform_int_distribution<int> symbol_dist(0, static_cast<int>(symbol_pool.size()) - 1);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_real_distribution<double> volume_dist(0.1, 7.0); // occasionally exceeds max_lot
    std::uniform_real_distribution<double> price_dist(1.0, 2050.0);
    std::uniform_real_distribution<double> pnl_dist(-350.0, 150.0);

    const int total_requests = 22;
    std::map<DecisionType, int> tally;

    for (int i = 1; i <= total_requests; ++i) {
        std::string symbol = symbol_pool[symbol_dist(rng)];
        OrderType type = side_dist(rng) == 0 ? OrderType::BUY : OrderType::SELL;
        double volume = std::round(volume_dist(rng) * 100.0) / 100.0;
        double price = std::round(price_dist(rng) * 100.0) / 100.0;

        TradeRequest request = make_request(1000 + i, symbol, type, volume, price);
        Decision decision = engine.process(request);
        tally[decision.type]++;

        // Demo-only: simulate a closed-trade P/L impact every few orders
        // so the daily loss limit branch actually gets triggered.
        if (decision.type != DecisionType::REJECTED && i % 4 == 0) {
            double pnl = std::round(pnl_dist(rng) * 100.0) / 100.0;
            risk_manager.simulate_pnl_event(pnl);
            logger.log("SIMULATED PNL EVENT: " + std::to_string(pnl) +
                       " (running daily P/L: " +
                       std::to_string(risk_manager.state().daily_realized_pnl) + ")");
        }

        logger.log("---");
    }

    logger.log("=== Simulation complete ===");

    std::cout << "\n================ SUMMARY ================\n";
    std::cout << "Total requests processed : " << total_requests << "\n";
    std::cout << "Approved                 : " << tally[DecisionType::APPROVED] << "\n";
    std::cout << "Modified                 : " << tally[DecisionType::MODIFIED] << "\n";
    std::cout << "Rejected                 : " << tally[DecisionType::REJECTED] << "\n";
    std::cout << "------------------------------------------\n";
    std::cout << "Final risk state:\n";
    std::cout << "  Total open trades       : " << risk_manager.state().total_open_trades << "\n";
    std::cout << "  Daily realized P/L      : " << std::fixed << std::setprecision(2)
              << risk_manager.state().daily_realized_pnl << "\n";
    std::cout << "  Exposure per symbol     :\n";
    for (const auto& [symbol, exposure] : risk_manager.state().exposure_per_symbol) {
        std::cout << "    " << symbol << " : " << exposure << " lots\n";
    }
    std::cout << "===========================================\n";
    std::cout << "Full audit trail written to: " << log_path << "\n";

    return 0;
}
