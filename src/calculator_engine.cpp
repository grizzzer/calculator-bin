#include "calculator_engine.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cctype>

namespace calc {

namespace {
    constexpr double PI = 3.14159265358979323846;
    constexpr double E = 2.71828182845904523536;
    constexpr double EPSILON = 1e-10;
    
    bool is_integer(double d) {
        return std::abs(d - std::round(d)) < EPSILON;
    }
    
    int64_t get_word_mask(WordSize size) {
        switch (size) {
            case WordSize::Byte:  return 0xFF;
            case WordSize::Word:  return 0xFFFF;
            case WordSize::DWord: return 0xFFFFFFFF;
            case WordSize::QWord: return static_cast<int64_t>(0xFFFFFFFFFFFFFFFFULL);
        }
        return static_cast<int64_t>(0xFFFFFFFFFFFFFFFFULL);
    }
}

CalculatorEngine::CalculatorEngine() {
    initialize_maps();
}

void CalculatorEngine::initialize_maps() {
    operator_map_["+"] = OperatorType::Add;
    operator_map_["-"] = OperatorType::Subtract;
    operator_map_["*"] = OperatorType::Multiply;
    operator_map_["/"] = OperatorType::Divide;
    operator_map_["%"] = OperatorType::Modulo;
    operator_map_["mod"] = OperatorType::Modulo;
    operator_map_["^"] = OperatorType::Power;
    operator_map_["**"] = OperatorType::Power;
    
    operator_map_["&"] = OperatorType::BitwiseAnd;
    operator_map_["and"] = OperatorType::BitwiseAnd;
    operator_map_["|"] = OperatorType::BitwiseOr;
    operator_map_["or"] = OperatorType::BitwiseOr;
    operator_map_["xor"] = OperatorType::BitwiseXor;
    operator_map_["~"] = OperatorType::BitwiseNot;
    operator_map_["not"] = OperatorType::BitwiseNot;
    operator_map_["<<"] = OperatorType::LeftShift;
    operator_map_["shl"] = OperatorType::LeftShift;
    operator_map_[">>"] = OperatorType::RightShift;
    operator_map_["shr"] = OperatorType::RightShift;
    
    operator_map_["&&"] = OperatorType::LogicalAnd;
    operator_map_["||"] = OperatorType::LogicalOr;
    operator_map_["!"] = OperatorType::LogicalNot;
    
    operator_map_["=="] = OperatorType::Equal;
    operator_map_["!="] = OperatorType::NotEqual;
    operator_map_["<>"] = OperatorType::NotEqual;
    operator_map_["<"] = OperatorType::Less;
    operator_map_["<="] = OperatorType::LessEqual;
    operator_map_[">"] = OperatorType::Greater;
    operator_map_[">="] = OperatorType::GreaterEqual;
    
    function_map_["sin"] = FunctionType::Sin;
    function_map_["cos"] = FunctionType::Cos;
    function_map_["tan"] = FunctionType::Tan;
    function_map_["asin"] = FunctionType::Asin;
    function_map_["arcsin"] = FunctionType::Asin;
    function_map_["acos"] = FunctionType::Acos;
    function_map_["arccos"] = FunctionType::Acos;
    function_map_["atan"] = FunctionType::Atan;
    function_map_["arctan"] = FunctionType::Atan;
    function_map_["sinh"] = FunctionType::Sinh;
    function_map_["cosh"] = FunctionType::Cosh;
    function_map_["tanh"] = FunctionType::Tanh;
    function_map_["log"] = FunctionType::Log;
    function_map_["log2"] = FunctionType::Log2;
    function_map_["log10"] = FunctionType::Log10;
    function_map_["lg"] = FunctionType::Log10;
    function_map_["ln"] = FunctionType::Ln;
    function_map_["sqrt"] = FunctionType::Sqrt;
    function_map_["cbrt"] = FunctionType::Cbrt;
    function_map_["abs"] = FunctionType::Abs;
    function_map_["floor"] = FunctionType::Floor;
    function_map_["ceil"] = FunctionType::Ceil;
    function_map_["round"] = FunctionType::Round;
    function_map_["exp"] = FunctionType::Exp;
    function_map_["fact"] = FunctionType::Factorial;
    function_map_["factorial"] = FunctionType::Factorial;
}

std::optional<OperatorType> CalculatorEngine::get_operator_type(const std::string& op) const {
    std::string key = op;
    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
    
    auto it = operator_map_.find(key);
    if (it != operator_map_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::optional<FunctionType> CalculatorEngine::get_function_type(const std::string& name) const {
    std::string key = name;
    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
    
    auto it = function_map_.find(key);
    if (it != function_map_.end()) {
        return it->second;
    }
    return std::nullopt;
}

double CalculatorEngine::to_double(const Value& v) {
    if (std::holds_alternative<double>(v)) {
        return std::get<double>(v);
    }
    return static_cast<double>(std::get<int64_t>(v));
}

int64_t CalculatorEngine::to_int(const Value& v) {
    if (std::holds_alternative<int64_t>(v)) {
        return std::get<int64_t>(v);
    }
    return static_cast<int64_t>(std::round(std::get<double>(v)));
}

bool CalculatorEngine::to_bool(const Value& v) {
    if (std::holds_alternative<double>(v)) {
        return std::abs(std::get<double>(v)) > EPSILON;
    }
    return std::get<int64_t>(v) != 0;
}

Value CalculatorEngine::from_bool(bool b) {
    return static_cast<int64_t>(b ? 1 : 0);
}

int64_t CalculatorEngine::apply_word_mask(int64_t value) const noexcept {
    return value & get_word_mask(word_size_);
}

double CalculatorEngine::to_radians(double degrees) const noexcept {
    return degrees * PI / 180.0;
}

double CalculatorEngine::to_degrees(double radians) const noexcept {
    return radians * 180.0 / PI;
}

Result<Value> CalculatorEngine::apply_binary_operator(
    OperatorType op, const Value& lhs, const Value& rhs) const 
{
    switch (op) {
        case OperatorType::Add:         return add(lhs, rhs);
        case OperatorType::Subtract:    return subtract(lhs, rhs);
        case OperatorType::Multiply:    return multiply(lhs, rhs);
        case OperatorType::Divide:      return divide(lhs, rhs);
        case OperatorType::Modulo:      return modulo(lhs, rhs);
        case OperatorType::Power:       return power(lhs, rhs);
        case OperatorType::BitwiseAnd:  return bitwise_and(lhs, rhs);
        case OperatorType::BitwiseOr:   return bitwise_or(lhs, rhs);
        case OperatorType::BitwiseXor:  return bitwise_xor(lhs, rhs);
        case OperatorType::LeftShift:   return left_shift(lhs, rhs);
        case OperatorType::RightShift:  return right_shift(lhs, rhs);
        case OperatorType::LogicalAnd:  return logical_and(lhs, rhs);
        case OperatorType::LogicalOr:   return logical_or(lhs, rhs);
        case OperatorType::Equal:       return compare_equal(lhs, rhs);
        case OperatorType::NotEqual:    return compare_not_equal(lhs, rhs);
        case OperatorType::Less:        return compare_less(lhs, rhs);
        case OperatorType::LessEqual:   return compare_less_equal(lhs, rhs);
        case OperatorType::Greater:     return compare_greater(lhs, rhs);
        case OperatorType::GreaterEqual: return compare_greater_equal(lhs, rhs);
        default:
            return Error::unknown_operator("binary");
    }
}

Result<Value> CalculatorEngine::apply_unary_operator(
    OperatorType op, const Value& operand) const 
{
    switch (op) {
        case OperatorType::UnaryMinus:
            if (std::holds_alternative<double>(operand)) {
                return Value(-std::get<double>(operand));
            }
            return Value(-std::get<int64_t>(operand));
            
        case OperatorType::UnaryPlus:
            return operand;
            
        case OperatorType::BitwiseNot:
            return bitwise_not(operand);
            
        case OperatorType::LogicalNot:
            return logical_not(operand);
            
        default:
            return Error::unknown_operator("unary");
    }
}

Result<Value> CalculatorEngine::add(const Value& a, const Value& b) const {
    bool is_float = std::holds_alternative<double>(a) || std::holds_alternative<double>(b);
    if (is_float) {
        return Value(to_double(a) + to_double(b));
    }
    return Value(to_int(a) + to_int(b));
}

Result<Value> CalculatorEngine::subtract(const Value& a, const Value& b) const {
    bool is_float = std::holds_alternative<double>(a) || std::holds_alternative<double>(b);
    if (is_float) {
        return Value(to_double(a) - to_double(b));
    }
    return Value(to_int(a) - to_int(b));
}

Result<Value> CalculatorEngine::multiply(const Value& a, const Value& b) const {
    bool is_float = std::holds_alternative<double>(a) || std::holds_alternative<double>(b);
    if (is_float) {
        return Value(to_double(a) * to_double(b));
    }
    return Value(to_int(a) * to_int(b));
}

Result<Value> CalculatorEngine::divide(const Value& a, const Value& b) const {
    double db = to_double(b);
    if (std::abs(db) < EPSILON) {
        return Error::division_by_zero();
    }
    
    double result = to_double(a) / db;
    if (is_integer(result) && std::abs(result) < static_cast<double>(std::numeric_limits<int64_t>::max())) {
        return Value(static_cast<int64_t>(std::round(result)));
    }
    return Value(result);
}

Result<Value> CalculatorEngine::modulo(const Value& a, const Value& b) const {
    int64_t ib = to_int(b);
    if (ib == 0) {
        return Error::division_by_zero();
    }
    return Value(to_int(a) % ib);
}

Result<Value> CalculatorEngine::power(const Value& a, const Value& b) const {
    double da = to_double(a);
    double db = to_double(b);
    
    if (da < 0 && !is_integer(db)) {
        return Error::invalid_argument("Cannot raise negative number to non-integer power");
    }
    
    double result = std::pow(da, db);
    if (std::isinf(result)) {
        return Error::overflow();
    }
    
    if (is_integer(da) && is_integer(db) && db >= 0 && is_integer(result) &&
        std::abs(result) < static_cast<double>(std::numeric_limits<int64_t>::max())) {
        return Value(static_cast<int64_t>(std::round(result)));
    }
    return Value(result);
}

Result<Value> CalculatorEngine::bitwise_and(const Value& a, const Value& b) const {
    return Value(apply_word_mask(to_int(a) & to_int(b)));
}

Result<Value> CalculatorEngine::bitwise_or(const Value& a, const Value& b) const {
    return Value(apply_word_mask(to_int(a) | to_int(b)));
}

Result<Value> CalculatorEngine::bitwise_xor(const Value& a, const Value& b) const {
    return Value(apply_word_mask(to_int(a) ^ to_int(b)));
}

Result<Value> CalculatorEngine::bitwise_not(const Value& a) const {
    return Value(apply_word_mask(~to_int(a)));
}

Result<Value> CalculatorEngine::left_shift(const Value& a, const Value& b) const {
    int64_t shift = to_int(b);
    if (shift < 0 || shift >= 64) {
        return Error::invalid_argument("Shift amount must be 0-63");
    }
    return Value(apply_word_mask(to_int(a) << shift));
}

Result<Value> CalculatorEngine::right_shift(const Value& a, const Value& b) const {
    int64_t shift = to_int(b);
    if (shift < 0 || shift >= 64) {
        return Error::invalid_argument("Shift amount must be 0-63");
    }
    uint64_t ua = static_cast<uint64_t>(apply_word_mask(to_int(a)));
    return Value(apply_word_mask(static_cast<int64_t>(ua >> shift)));
}

Result<Value> CalculatorEngine::logical_and(const Value& a, const Value& b) const {
    return from_bool(to_bool(a) && to_bool(b));
}

Result<Value> CalculatorEngine::logical_or(const Value& a, const Value& b) const {
    return from_bool(to_bool(a) || to_bool(b));
}

Result<Value> CalculatorEngine::logical_not(const Value& a) const {
    return from_bool(!to_bool(a));
}

Result<Value> CalculatorEngine::compare_equal(const Value& a, const Value& b) const {
    return from_bool(std::abs(to_double(a) - to_double(b)) < EPSILON);
}

Result<Value> CalculatorEngine::compare_not_equal(const Value& a, const Value& b) const {
    return from_bool(std::abs(to_double(a) - to_double(b)) >= EPSILON);
}

Result<Value> CalculatorEngine::compare_less(const Value& a, const Value& b) const {
    return from_bool(to_double(a) < to_double(b));
}

Result<Value> CalculatorEngine::compare_less_equal(const Value& a, const Value& b) const {
    return from_bool(to_double(a) <= to_double(b));
}

Result<Value> CalculatorEngine::compare_greater(const Value& a, const Value& b) const {
    return from_bool(to_double(a) > to_double(b));
}

Result<Value> CalculatorEngine::compare_greater_equal(const Value& a, const Value& b) const {
    return from_bool(to_double(a) >= to_double(b));
}

Result<Value> CalculatorEngine::func_sin(double x) const {
    if (use_degrees_) x = to_radians(x);
    return Value(std::sin(x));
}

Result<Value> CalculatorEngine::func_cos(double x) const {
    if (use_degrees_) x = to_radians(x);
    return Value(std::cos(x));
}

Result<Value> CalculatorEngine::func_tan(double x) const {
    if (use_degrees_) x = to_radians(x);
    double cos_x = std::cos(x);
    if (std::abs(cos_x) < EPSILON) {
        return Error::invalid_argument("tan undefined at this angle");
    }
    return Value(std::tan(x));
}

Result<Value> CalculatorEngine::func_asin(double x) const {
    if (x < -1.0 || x > 1.0) {
        return Error::invalid_argument("asin domain: [-1, 1]");
    }
    double result = std::asin(x);
    return Value(use_degrees_ ? to_degrees(result) : result);
}

Result<Value> CalculatorEngine::func_acos(double x) const {
    if (x < -1.0 || x > 1.0) {
        return Error::invalid_argument("acos domain: [-1, 1]");
    }
    double result = std::acos(x);
    return Value(use_degrees_ ? to_degrees(result) : result);
}

Result<Value> CalculatorEngine::func_atan(double x) const {
    double result = std::atan(x);
    return Value(use_degrees_ ? to_degrees(result) : result);
}

Result<Value> CalculatorEngine::func_log(double x, double base) const {
    if (x <= 0) {
        return Error::invalid_argument("log domain: x > 0");
    }
    if (base <= 0 || std::abs(base - 1.0) < EPSILON) {
        return Error::invalid_argument("log base must be > 0 and != 1");
    }
    return Value(std::log(x) / std::log(base));
}

Result<Value> CalculatorEngine::func_sqrt(double x) const {
    if (x < 0) {
        return Error::invalid_argument("sqrt domain: x >= 0");
    }
    return Value(std::sqrt(x));
}

Result<Value> CalculatorEngine::func_factorial(int64_t n) const {
    if (n < 0) {
        return Error::invalid_argument("factorial domain: n >= 0");
    }
    if (n > 20) {
        double result = 1.0;
        for (int64_t i = 2; i <= n; ++i) {
            result *= static_cast<double>(i);
        }
        return Value(result);
    }
    
    int64_t result = 1;
    for (int64_t i = 2; i <= n; ++i) {
        result *= i;
    }
    return Value(result);
}

Result<Value> CalculatorEngine::evaluate_function(
    FunctionType func, const std::vector<Value>& args) const 
{
    if (args.empty()) {
        return Error::invalid_argument("Function requires at least one argument");
    }
    
    double x = to_double(args[0]);
    
    switch (func) {
        case FunctionType::Sin:   return func_sin(x);
        case FunctionType::Cos:   return func_cos(x);
        case FunctionType::Tan:   return func_tan(x);
        case FunctionType::Asin:  return func_asin(x);
        case FunctionType::Acos:  return func_acos(x);
        case FunctionType::Atan:  return func_atan(x);
        case FunctionType::Sinh:  return Value(std::sinh(x));
        case FunctionType::Cosh:  return Value(std::cosh(x));
        case FunctionType::Tanh:  return Value(std::tanh(x));
        
        case FunctionType::Log:
            if (args.size() >= 2) {
                return func_log(x, to_double(args[1]));
            }
            return func_log(x, 10.0);
            
        case FunctionType::Log2:  return func_log(x, 2.0);
        case FunctionType::Log10: return func_log(x, 10.0);
        case FunctionType::Ln:    return func_log(x, E);
        
        case FunctionType::Sqrt:  return func_sqrt(x);
        case FunctionType::Cbrt:  return Value(std::cbrt(x));
        
        case FunctionType::Abs:
            if (std::holds_alternative<int64_t>(args[0])) {
                return Value(std::abs(to_int(args[0])));
            }
            return Value(std::abs(x));
            
        case FunctionType::Floor: return Value(static_cast<int64_t>(std::floor(x)));
        case FunctionType::Ceil:  return Value(static_cast<int64_t>(std::ceil(x)));
        case FunctionType::Round: return Value(static_cast<int64_t>(std::round(x)));
        case FunctionType::Exp:   return Value(std::exp(x));
        
        case FunctionType::Factorial:
            return func_factorial(to_int(args[0]));
            
        default:
            return Error::unknown_function("unknown");
    }
}

std::string CalculatorEngine::format_value(const Value& v, NumberBase base) const {
    if (std::holds_alternative<double>(v)) {
        std::ostringstream oss;
        oss << std::setprecision(15) << std::get<double>(v);
        std::string s = oss.str();
        
        if (s.find('.') != std::string::npos) {
            size_t last_non_zero = s.find_last_not_of('0');
            if (s[last_non_zero] == '.') {
                s = s.substr(0, last_non_zero);
            } else {
                s = s.substr(0, last_non_zero + 1);
            }
        }
        return s;
    }
    
    int64_t masked = apply_word_mask(std::get<int64_t>(v));
    std::ostringstream oss;
    
    switch (base) {
        case NumberBase::Binary: {
            if (masked == 0) return "0";
            std::string binary;
            uint64_t uval = static_cast<uint64_t>(masked);
            while (uval > 0) {
                binary = (uval & 1 ? "1" : "0") + binary;
                uval >>= 1;
            }
            return binary;
        }
        case NumberBase::Octal:
            oss << std::oct << masked;
            break;
        case NumberBase::Decimal:
            oss << std::dec << masked;
            break;
        case NumberBase::Hexadecimal:
            oss << std::uppercase << std::hex << masked;
            break;
    }
    return oss.str();
}

Result<int64_t> CalculatorEngine::parse_number(const std::string& str, NumberBase base) {
    if (str.empty()) {
        return Error::invalid_expression();
    }
    
    std::string s = str;
    
    if (s.size() >= 2 && s[0] == '0') {
        char c = s[1];
        if (c == 'x' || c == 'X' || c == 'b' || c == 'B' || c == 'o' || c == 'O') {
            s = s.substr(2);
        }
    }
    
    try {
        size_t pos;
        int64_t result = std::stoll(s, &pos, static_cast<int>(base));
        if (pos != s.size()) {
            return Error::invalid_expression();
        }
        return result;
    } catch (const std::out_of_range&) {
        return Error::overflow();
    } catch (const std::invalid_argument&) {
        return Error::invalid_expression();
    }
}

} // namespace calc
