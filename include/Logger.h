#pragma once

#include <string>
#include <fstream>
#include <mutex>

namespace mt5demo {

// Writes a structured, timestamped audit trail to both stdout and a log
// file -- the same idea as the audit logs a broker's compliance team
// would expect from a live Manager API plugin.
class Logger {
public:
    explicit Logger(const std::string& log_file_path);
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void log(const std::string& message);

    void log_order_received(int client_id, const std::string& symbol,
                             const std::string& side, double volume, double price);
    void log_rule_check(bool pass, const std::string& details);
    void log_decision(const std::string& decision_text, const std::string& reason);

private:
    std::ofstream m_file;
    std::mutex m_mutex;

    std::string timestamp() const;
};

} // namespace mt5demo
