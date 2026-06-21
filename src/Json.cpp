#include "Json.h"
#include <stdexcept>
#include <cctype>
#include <cstdlib>

namespace mt5demo {

bool JsonValue::has(const std::string& key) const {
    return type == Type::Object && object_value.find(key) != object_value.end();
}

const JsonValue& JsonValue::operator[](const std::string& key) const {
    static JsonValue null_value;
    auto it = object_value.find(key);
    if (it == object_value.end()) return null_value;
    return it->second;
}

const JsonValue& JsonValue::operator[](size_t index) const {
    static JsonValue null_value;
    if (index >= array_value.size()) return null_value;
    return array_value[index];
}

double JsonValue::as_double(double fallback) const {
    return type == Type::Number ? number_value : fallback;
}

int JsonValue::as_int(int fallback) const {
    return type == Type::Number ? static_cast<int>(number_value) : fallback;
}

std::string JsonValue::as_string(const std::string& fallback) const {
    return type == Type::String ? string_value : fallback;
}

bool JsonValue::as_bool(bool fallback) const {
    return type == Type::Bool ? bool_value : fallback;
}

JsonValue JsonParser::parse(const std::string& text) {
    JsonParser parser(text);
    parser.skip_whitespace();
    JsonValue value = parser.parse_value();
    return value;
}

void JsonParser::skip_whitespace() {
    while (m_pos < m_text.size() &&
           std::isspace(static_cast<unsigned char>(m_text[m_pos]))) {
        ++m_pos;
    }
}

char JsonParser::peek() const {
    if (m_pos >= m_text.size()) return '\0';
    return m_text[m_pos];
}

char JsonParser::advance() {
    if (m_pos >= m_text.size()) {
        throw std::runtime_error("JsonParser: unexpected end of input");
    }
    return m_text[m_pos++];
}

bool JsonParser::match(char expected) {
    skip_whitespace();
    if (peek() == expected) {
        ++m_pos;
        return true;
    }
    return false;
}

JsonValue JsonParser::parse_value() {
    skip_whitespace();
    char c = peek();
    if (c == '{') return parse_object();
    if (c == '[') return parse_array();
    if (c == '"') return parse_string_value();
    if (c == 't' || c == 'f' || c == 'n') return parse_literal();
    return parse_number();
}

JsonValue JsonParser::parse_object() {
    JsonValue value;
    value.type = JsonValue::Type::Object;

    if (!match('{')) throw std::runtime_error("JsonParser: expected '{'");
    skip_whitespace();
    if (match('}')) return value; // empty object

    while (true) {
        skip_whitespace();
        std::string key = parse_raw_string();
        skip_whitespace();
        if (!match(':')) throw std::runtime_error("JsonParser: expected ':' after key");
        JsonValue child = parse_value();
        value.object_value[key] = child;

        skip_whitespace();
        if (match(',')) continue;
        if (match('}')) break;
        throw std::runtime_error("JsonParser: expected ',' or '}' in object");
    }
    return value;
}

JsonValue JsonParser::parse_array() {
    JsonValue value;
    value.type = JsonValue::Type::Array;

    if (!match('[')) throw std::runtime_error("JsonParser: expected '['");
    skip_whitespace();
    if (match(']')) return value; // empty array

    while (true) {
        JsonValue child = parse_value();
        value.array_value.push_back(child);

        skip_whitespace();
        if (match(',')) continue;
        if (match(']')) break;
        throw std::runtime_error("JsonParser: expected ',' or ']' in array");
    }
    return value;
}

std::string JsonParser::parse_raw_string() {
    skip_whitespace();
    if (!match('"')) throw std::runtime_error("JsonParser: expected '\"'");

    std::string result;
    while (true) {
        char c = advance();
        if (c == '"') break;
        if (c == '\\') {
            char escaped = advance();
            switch (escaped) {
                case '"':  result += '"';  break;
                case '\\': result += '\\'; break;
                case '/':  result += '/';  break;
                case 'n':  result += '\n'; break;
                case 't':  result += '\t'; break;
                case 'r':  result += '\r'; break;
                default:   result += escaped; break;
            }
        } else {
            result += c;
        }
    }
    return result;
}

JsonValue JsonParser::parse_string_value() {
    JsonValue value;
    value.type = JsonValue::Type::String;
    value.string_value = parse_raw_string();
    return value;
}

JsonValue JsonParser::parse_number() {
    skip_whitespace();
    size_t start = m_pos;
    if (peek() == '-' || peek() == '+') ++m_pos;
    while (m_pos < m_text.size() &&
           (std::isdigit(static_cast<unsigned char>(m_text[m_pos])) ||
            m_text[m_pos] == '.' || m_text[m_pos] == 'e' || m_text[m_pos] == 'E' ||
            m_text[m_pos] == '+' || m_text[m_pos] == '-')) {
        ++m_pos;
    }
    std::string num_str = m_text.substr(start, m_pos - start);
    if (num_str.empty()) {
        throw std::runtime_error("JsonParser: invalid number literal");
    }
    JsonValue value;
    value.type = JsonValue::Type::Number;
    value.number_value = std::strtod(num_str.c_str(), nullptr);
    return value;
}

JsonValue JsonParser::parse_literal() {
    skip_whitespace();
    JsonValue value;
    if (m_text.compare(m_pos, 4, "true") == 0) {
        value.type = JsonValue::Type::Bool;
        value.bool_value = true;
        m_pos += 4;
    } else if (m_text.compare(m_pos, 5, "false") == 0) {
        value.type = JsonValue::Type::Bool;
        value.bool_value = false;
        m_pos += 5;
    } else if (m_text.compare(m_pos, 4, "null") == 0) {
        value.type = JsonValue::Type::Null;
        m_pos += 4;
    } else {
        throw std::runtime_error("JsonParser: invalid literal");
    }
    return value;
}

} // namespace mt5demo
