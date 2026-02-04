#pragma once

#include "types.h"
#include <functional>
#include <unordered_map>
#include <string>
#include <cmath>
#include <limits>
#include <vector>

namespace calc {

class CalculatorEngine {
public:
    CalculatorEngine();
    ~CalculatorEngine() = default;
    
    void set_mode(CalculatorMode mode) noexcept { mode_ = mode; }
    void set_word_size(WordSize size) noexcept { word_size_ = size; }
    void set_angle_in_degrees(bool degrees) noexcept { use_degrees_ = degrees; }
    
    CalculatorMode mode() const noexcept { return mode_; }
    WordSize word_size() const noexcept { return word_size_; }
    bool angle_in_degrees() const noexcept { return use_degrees_; }
    
    Result<Value> apply_binary_operator(OperatorType op, const Value& lhs, const Value& rhs) const;
    Result<Value> apply_unary_operator(OperatorType op, const Value& operand) const;
    Result<Value> evaluate_function(FunctionType func, const std::vector<Value>& args) const;
    
    std::optional<OperatorType> get_operator_type(const std::string& op) const;
    std::optional<FunctionType> get_function_type(const std::string& name) const;
    
    static double to_double(const Value& v);
    static int64_t to_int(const Value& v);
    static bool to_bool(const Value& v);
    static Value from_bool(bool b);
    
    std::string format_value(const Value& v, NumberBase base) const;
    static Result<int64_t> parse_number(const std::string& str, NumberBase base);
    
    int64_t apply_word_mask(int64_t value) const noexcept;

private:
    Result<Value> add(const Value& a, const Value& b) const;
    Result<Value> subtract(const Value& a, const Value& b) const;
    Result<Value> multiply(const Value& a, const Value& b) const;
    Result<Value> divide(const Value& a, const Value& b) const;
    Result<Value> modulo(const Value& a, const Value& b) const;
    Result<Value> power(const Value& a, const Value& b) const;
    
    Result<Value> bitwise_and(const Value& a, const Value& b) const;
    Result<Value> bitwise_or(const Value& a, const Value& b) const;
    Result<Value> bitwise_xor(const Value& a, const Value& b) const;
    Result<Value> bitwise_not(const Value& a) const;
    Result<Value> left_shift(const Value& a, const Value& b) const;
    Result<Value> right_shift(const Value& a, const Value& b) const;
    
    Result<Value> logical_and(const Value& a, const Value& b) const;
    Result<Value> logical_or(const Value& a, const Value& b) const;
    Result<Value> logical_not(const Value& a) const;
    
    Result<Value> compare_equal(const Value& a, const Value& b) const;
    Result<Value> compare_not_equal(const Value& a, const Value& b) const;
    Result<Value> compare_less(const Value& a, const Value& b) const;
    Result<Value> compare_less_equal(const Value& a, const Value& b) const;
    Result<Value> compare_greater(const Value& a, const Value& b) const;
    Result<Value> compare_greater_equal(const Value& a, const Value& b) const;
    
    Result<Value> func_sin(double x) const;
    Result<Value> func_cos(double x) const;
    Result<Value> func_tan(double x) const;
    Result<Value> func_asin(double x) const;
    Result<Value> func_acos(double x) const;
    Result<Value> func_atan(double x) const;
    Result<Value> func_log(double x, double base) const;
    Result<Value> func_sqrt(double x) const;
    Result<Value> func_factorial(int64_t n) const;
    
    double to_radians(double degrees) const noexcept;
    double to_degrees(double radians) const noexcept;
    
    CalculatorMode mode_{CalculatorMode::Standard};
    WordSize word_size_{WordSize::QWord};
    bool use_degrees_{true};
    
    std::unordered_map<std::string, OperatorType> operator_map_;
    std::unordered_map<std::string, FunctionType> function_map_;
    
    void initialize_maps();
};

} // namespace calc
