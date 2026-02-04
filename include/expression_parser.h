#pragma once

#include "types.h"
#include "calculator_engine.h"
#include <string>
#include <vector>

namespace calc {

class Lexer {
public:
    explicit Lexer(const std::string& input, NumberBase base = NumberBase::Decimal);
    
    Result<Token> next_token();
    Result<std::vector<Token>> tokenize();
    
    size_t position() const noexcept { return pos_; }
    bool at_end() const noexcept { return pos_ >= input_.size(); }

private:
    void skip_whitespace();
    Result<Token> read_number();
    Result<Token> read_identifier();
    Result<Token> read_operator();
    
    bool is_hex_digit(char c) const noexcept;
    bool is_valid_digit(char c) const noexcept;
    
    std::string input_;
    size_t pos_{0};
    NumberBase base_;
};

class ExpressionParser {
public:
    explicit ExpressionParser(CalculatorEngine& engine);
    
    Result<Value> parse(const std::string& expression, NumberBase base = NumberBase::Decimal);
    Result<void> validate(const std::string& expression, NumberBase base = NumberBase::Decimal);

private:
    Result<Value> parse_expression(int min_precedence = 0);
    Result<Value> parse_primary();
    Result<Value> parse_unary();
    Result<Value> parse_function_call(const std::string& name);
    Result<Value> parse_parenthesized();
    
    const Token& current() const;
    const Token& peek() const;
    void advance();
    bool match(TokenType type);
    bool check(TokenType type) const;
    Result<void> expect(TokenType type, const std::string& message);
    
    std::optional<OperatorType> get_binary_operator() const;
    std::optional<OperatorType> get_unary_operator() const;
    int get_operator_precedence(OperatorType op) const;
    
    CalculatorEngine& engine_;
    std::vector<Token> tokens_;
    size_t current_pos_{0};
};

} // namespace calc
