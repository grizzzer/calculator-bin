#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <optional>
#include <stdexcept>

namespace calc {

/**
 * @brief Supported number bases for display and input
 */
enum class NumberBase : uint8_t {
    Binary = 2,
    Octal = 8,
    Decimal = 10,
    Hexadecimal = 16
};

/**
 * @brief Calculator operation modes
 */
enum class CalculatorMode : uint8_t {
    Standard,
    Programmer,
    Scientific
};

/**
 * @brief Word size for programmer mode operations
 */
enum class WordSize : uint8_t {
    Byte = 8,
    Word = 16,
    DWord = 32,
    QWord = 64
};

/**
 * @brief Token types for expression parsing
 */
enum class TokenType : uint8_t {
    Number,
    Operator,
    Function,
    LeftParen,
    RightParen,
    Comma,
    End
};

/**
 * @brief Operator types
 */
enum class OperatorType : uint8_t {
    Add, Subtract, Multiply, Divide, Modulo, Power,
    BitwiseAnd, BitwiseOr, BitwiseXor, BitwiseNot, LeftShift, RightShift,
    LogicalAnd, LogicalOr, LogicalNot,
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    UnaryMinus, UnaryPlus
};

/**
 * @brief Function types
 */
enum class FunctionType : uint8_t {
    Sin, Cos, Tan, Asin, Acos, Atan,
    Sinh, Cosh, Tanh,
    Log, Log2, Log10, Ln,
    Sqrt, Cbrt, Abs, Floor, Ceil, Round, Exp, Factorial
};

/**
 * @brief Value type
 */
using Value = std::variant<int64_t, double>;

/**
 * @brief Error information
 */
struct Error {
    std::string message;
    size_t position{0};
    
    Error() = default;
    Error(const std::string& msg, size_t pos = 0) : message(msg), position(pos) {}
    
    static Error none() { return Error(); }
    static Error division_by_zero() { return Error("Division by zero"); }
    static Error invalid_expression(size_t pos = 0) { return Error("Invalid expression", pos); }
    static Error unmatched_paren(size_t pos = 0) { return Error("Unmatched parenthesis", pos); }
    static Error unknown_operator(const std::string& op, size_t pos = 0) { 
        return Error("Unknown operator: " + op, pos); 
    }
    static Error unknown_function(const std::string& func, size_t pos = 0) { 
        return Error("Unknown function: " + func, pos); 
    }
    static Error invalid_argument(const std::string& msg) { return Error(msg); }
    static Error overflow() { return Error("Numeric overflow"); }
    static Error syntax_error(const std::string& msg, size_t pos = 0) { return Error(msg, pos); }
};

/**
 * @brief Result type (замена std::expected для C++17)
 */
template<typename T>
class Result {
public:
    Result(const T& value) : value_(value), has_value_(true) {}
    Result(T&& value) : value_(std::move(value)), has_value_(true) {}
    Result(const Error& error) : error_(error), has_value_(false) {}
    
    bool has_value() const noexcept { return has_value_; }
    explicit operator bool() const noexcept { return has_value_; }
    
    T& value() { 
        if (!has_value_) throw std::runtime_error(error_.message);
        return value_; 
    }
    const T& value() const { 
        if (!has_value_) throw std::runtime_error(error_.message);
        return value_; 
    }
    
    T& operator*() { return value(); }
    const T& operator*() const { return value(); }
    
    const Error& error() const { return error_; }
    
private:
    T value_{};
    Error error_;
    bool has_value_;
};

// Специализация для void
template<>
class Result<void> {
public:
    Result() : has_value_(true) {}
    Result(const Error& error) : error_(error), has_value_(false) {}
    
    bool has_value() const noexcept { return has_value_; }
    explicit operator bool() const noexcept { return has_value_; }
    const Error& error() const { return error_; }
    
private:
    Error error_;
    bool has_value_;
};

/**
 * @brief Token structure
 */
struct Token {
    TokenType type;
    std::string value;
    size_t position{0};
};

/**
 * @brief History entry
 */
struct HistoryEntry {
    std::string expression;
    std::string result;
    CalculatorMode mode;
    NumberBase base;
    int64_t timestamp;
};

/**
 * @brief Get operator precedence
 */
inline int get_precedence(OperatorType op) noexcept {
    switch (op) {
        case OperatorType::LogicalOr:   return 1;
        case OperatorType::LogicalAnd:  return 2;
        case OperatorType::BitwiseOr:   return 3;
        case OperatorType::BitwiseXor:  return 4;
        case OperatorType::BitwiseAnd:  return 5;
        case OperatorType::Equal:
        case OperatorType::NotEqual:    return 6;
        case OperatorType::Less:
        case OperatorType::LessEqual:
        case OperatorType::Greater:
        case OperatorType::GreaterEqual: return 7;
        case OperatorType::LeftShift:
        case OperatorType::RightShift:  return 8;
        case OperatorType::Add:
        case OperatorType::Subtract:    return 9;
        case OperatorType::Multiply:
        case OperatorType::Divide:
        case OperatorType::Modulo:      return 10;
        case OperatorType::Power:       return 11;
        case OperatorType::UnaryMinus:
        case OperatorType::UnaryPlus:
        case OperatorType::BitwiseNot:
        case OperatorType::LogicalNot:  return 12;
        default: return 0;
    }
}

inline bool is_right_associative(OperatorType op) noexcept {
    return op == OperatorType::Power || 
           op == OperatorType::UnaryMinus || 
           op == OperatorType::UnaryPlus ||
           op == OperatorType::BitwiseNot ||
           op == OperatorType::LogicalNot;
}

inline bool is_unary(OperatorType op) noexcept {
    return op == OperatorType::UnaryMinus || 
           op == OperatorType::UnaryPlus ||
           op == OperatorType::BitwiseNot ||
           op == OperatorType::LogicalNot;
}

} // namespace calc
