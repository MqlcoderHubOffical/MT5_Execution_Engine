#include "Logger.h"

#include <iostream>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <stdexcept>

namespace mt5demo {

Logger::Logger(const std::string& log_file_path) {
    m_file.open(log_file_path, std::ios::out | std::ios::trunc);
    if (!m_file.is_open()) {
        throw std::runtime_error("Logger: could not open log file '" + log_file_path + "'");
    }
}

Logger::~Logger() {
    if (m_file.is_open()) m_file.close();
}

std::string Logger::timestamp() const {
    auto now = std::chrono::system_clock::now();
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now_time);
#else
    localtime_r(&now_time, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void Logger::log(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::string line = "[" + timestamp() + "] " + message;
    std::cout << line << std::endl;
    m_file << line << std::endl;
}

void Logger::log_order_received(int client_id, const std::string& symbol,
                                 const std::string& side, double volume, double price) {
    std::ostringstream oss;
    oss << "ORDER RECEIVED: client=" << client_id << " " << side << " " << symbol
        << " " << volume << " lot @ " << price;
    log(oss.str());
}

void Logger::log_rule_check(bool pass, const std::string& details) {
    log(std::string("RULE CHECK: ") + (pass ? "PASS" : "FAIL") + " (" + details + ")");
}

void Logger::log_decision(const std::string& decision_text, const std::string& reason) {
    std::string line = "DECISION: " + decision_text;
    if (!reason.empty()) line += " (" + reason + ")";
    log(line);
}

} // namespace mt5demo
