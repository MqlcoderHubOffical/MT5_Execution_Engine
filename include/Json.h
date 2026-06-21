#pragma once

#include <string>
#include <vector>
#include <map>

namespace mt5demo {

// A small, dependency-free JSON value/parser used to read config.json.
// Intentionally minimal: it supports exactly the JSON features this
// project needs (objects, arrays, strings, numbers, bools) so the demo
// builds with nothing but the STL. In the real Manager API codebase this
// would typically be swapped for nlohmann/json or the broker's own
// config-loading utility.
class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool bool_value = false;
    double number_value = 0.0;
    std::string string_value;
    std::vector<JsonValue> array_value;
    std::map<std::string, JsonValue> object_value;

    bool is_object() const { return type == Type::Object; }
    bool is_array() const { return type == Type::Array; }
    bool has(const std::string& key) const;

    const JsonValue& operator[](const std::string& key) const;
    const JsonValue& operator[](size_t index) const;

    double as_double(double fallback = 0.0) const;
    int as_int(int fallback = 0) const;
    std::string as_string(const std::string& fallback = "") const;
    bool as_bool(bool fallback = false) const;
};

class JsonParser {
public:
    static JsonValue parse(const std::string& text);

private:
    explicit JsonParser(const std::string& text) : m_text(text) {}

    JsonValue parse_value();
    JsonValue parse_object();
    JsonValue parse_array();
    JsonValue parse_string_value();
    JsonValue parse_number();
    JsonValue parse_literal();

    void skip_whitespace();
    char peek() const;
    char advance();
    bool match(char expected);
    std::string parse_raw_string();

    std::string m_text;
    size_t m_pos = 0;
};

} // namespace mt5demo
