#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <utility>
#include <variant>

namespace dx {

enum class ValueKind : std::uint8_t {
    None = 0,
    Int,
    Str,
    Bool
};

class Value {
public:
    Value() noexcept : data_(std::monostate{}) {}

    static Value none() noexcept { return Value(); }
    static Value fromInt(std::int64_t v) noexcept { return Value(v); }
    static Value fromStr(std::string v) noexcept { return Value(std::move(v)); }
    static Value fromBool(bool v) noexcept { return Value(v); }

    ValueKind kind() const noexcept {
        return static_cast<ValueKind>(data_.index());
    }

    bool isNone() const noexcept { return kind() == ValueKind::None; }
    bool isInt() const noexcept { return kind() == ValueKind::Int; }
    bool isStr() const noexcept { return kind() == ValueKind::Str; }
    bool isBool() const noexcept { return kind() == ValueKind::Bool; }

    std::int64_t asInt() const { return std::get<std::int64_t>(data_); }
    const std::string& asStr() const { return std::get<std::string>(data_); }
    std::string& asStr() { return std::get<std::string>(data_); }
    bool asBool() const { return std::get<bool>(data_); }

    const char* typeName() const noexcept {
        switch (kind()) {
            case ValueKind::None: return "none";
            case ValueKind::Int:  return "int";
            case ValueKind::Str:  return "str";
            case ValueKind::Bool: return "bool";
        }
        return "unknown";
    }

    void print(std::ostream& os) const {
        switch (kind()) {
            case ValueKind::None: os << "none"; break;
            case ValueKind::Int:  os << asInt(); break;
            case ValueKind::Str:  os << asStr(); break;
            case ValueKind::Bool: os << (asBool() ? "true" : "false"); break;
        }
    }

private:
    explicit Value(std::int64_t v) noexcept : data_(v) {}
    explicit Value(std::string v) noexcept : data_(std::move(v)) {}
    explicit Value(bool v) noexcept : data_(v) {}

    std::variant<std::monostate, std::int64_t, std::string, bool> data_;
};

} // namespace dx
