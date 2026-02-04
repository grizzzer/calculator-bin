#include "expression_parser.h"
#include <cctype>
#include <algorithm>

namespace calc {

Lexer::Lexer(const std::string& input, NumberBase base)
    : input_(input), base_(base) {}

void Lexer::skip_whitespace() {
    while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) {
        ++pos_;
    }
}

bool Lexer::is_hex_digit(char c) const noexcept {
    return std::isxdigit(static_cast<unsigned char>(c));
}

bool Lexer::is_valid_digit(char c) const noexcept {
    unsigned char uc = static_cast<unsigned char>(c);
    
    switch (base_) {
        case NumberBase::Binary:
            return c == '0' || c == '1';
        case NumberBase::Octal:
            return c >= '0' && c <= '7';
        case NumberBase::Decimal:
            return std::isdigit(uc);
        case NumberBase::Hexadecimal:
            return std::isxdigit(uc);
    }
    return false;
}

Result<Token> Lexer::read_number() {
    size_t start = pos_;
    
    if (pos_ + 1 < input_.size() && input_[pos_] == '0') {
        char next = input_[pos_ + 1];
        if (next == 'x' || next == 'X') {
            pos_ += 2;
            while (pos_ < input_.size() && is_hex_digit(input_[pos_])) {
                ++pos_;
            }
            return Token{TokenType::Number, input_.substr(start, pos_ - start), start};
        } else if (next == 'b' || next == 'B') {
            pos_ += 2;
            while (pos_ < input_.size() && (input_[pos_] == '0' || input_[pos_] == '1')) {
                ++pos_;
            }
            return Token{TokenType::Number, input_.substr(start, pos_ - start), start};
        } else if (next == 'o' || next == 'O') {
            pos_ += 2;
            while (pos_ < input_.size() && input_[pos_] >= '0' && input_[pos_] <= '7') {
                ++pos_;
            }
            return Token{TokenType::Number, input_.substr(start, pos_ - start), start};
        }
    }
    
    while (pos_ < input_.size() && is_valid_digit(input_[pos_])) {
        ++pos_;
    }
    
    if (pos_ < input_.size() && input_[pos_] == '.' && base_ == NumberBase::Decimal) {
        ++pos_;
        while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
    }
    
    if (pos_ < input_.size() && (input_[pos_] == 'e' || input_[pos_] == 'E') && 
        base_ == NumberBase::Decimal) {
        ++pos_;
        if (pos_ < input_.size() && (input_[pos_] == '+' || input_[pos_] == '-')) {
            ++pos_;
        }
        size_t exp_start = pos_;
        while (pos_ < input_.size() && std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
            ++pos_;
        }
        if (pos_ == exp_start) {
            return Error::syntax_error("Invalid exponent", start);
        }
    }
    
    if (pos_ == start) {
        return Error::syntax_error("Expected number", start);
    }
    
    return Token{TokenType::Number, input_.substr(start, pos_ - start), start};
}

Result<Token> Lexer::read_identifier() {
    size_t start = pos_;
    
    while (pos_ < input_.size() && 
           (std::isalnum(static_cast<unsigned char>(input_[pos_])) || input_[pos_] == '_')) {
        ++pos_;
    }
    
    std::string name = input_.substr(start, pos_ - start);
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);
    
    if (lower_name == "and" || lower_name == "or" || lower_name == "xor" || 
        lower_name == "not" || lower_name == "mod" || lower_name == "shl" || 
        lower_name == "shr") {
        return Token{TokenType::Operator, lower_name, start};
    }
    
    return Token{TokenType::Function, lower_name, start};
}

Result<Token> Lexer::read_operator() {
    size_t start = pos_;
    char c = input_[pos_];
    
    if (pos_ + 1 < input_.size()) {
        std::string two_char = input_.substr(pos_, 2);
        
        if (two_char == "<<" || two_char == ">>" || two_char == "**" ||
            two_char == "==" || two_char == "!=" || two_char == "<>" ||
            two_char == "<=" || two_char == ">=" || two_char == "&&" ||
            two_char == "||") {
            pos_ += 2;
            return Token{TokenType::Operator, two_char, start};
        }
    }
    
    if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
        c == '^' || c == '&' || c == '|' || c == '~' || c == '!' ||
        c == '<' || c == '>') {
        ++pos_;
        return Token{TokenType::Operator, std::string(1, c), start};
    }
    
    return Error::syntax_error(std::string("Unknown operator: ") + c, start);
}

Result<Token> Lexer::next_token() {
    skip_whitespace();
    
    if (at_end()) {
        return Token{TokenType::End, "", pos_};
    }
    
    char c = input_[pos_];
    size_t start = pos_;
    
    if (c == '(') {
        ++pos_;
        return Token{TokenType::LeftParen, "(", start};
    }
    if (c == ')') {
        ++pos_;
        return Token{TokenType::RightParen, ")", start};
    }
    if (c == ',') {
        ++pos_;
        return Token{TokenType::Comma, ",", start};
    }
    
    if (std::isdigit(static_cast<unsigned char>(c)) || 
        (c == '.' && pos_ + 1 < input_.size() && 
         std::isdigit(static_cast<unsigned char>(input_[pos_ + 1])))) {
        return read_number();
    }
    
    if (base_ == NumberBase::Hexadecimal && is_hex_digit(c) && 
        !std::isdigit(static_cast<unsigned char>(c))) {
        return read_number();
    }
    
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        return read_identifier();
    }
    
    return read_operator();
}

Result<std::vector<Token>> Lexer::tokenize() {
    std::vector<Token> tokens;
    
    while (!at_end()) {
        auto result = next_token();
        if (!result) {
            return result.error();
        }
        
        if (result.value().type == TokenType::End) {
            break;
        }
        
        tokens.push_back(result.value());
    }
    
    tokens.push_back(Token{TokenType::End, "", pos_});
    return tokens;
}

ExpressionParser::ExpressionParser(CalculatorEngine& engine)
    : engine_(engine) {}

Result<Value> ExpressionParser::parse(const std::string& expression, NumberBase base) {
    if (expression.empty()) {
        return Error::invalid_expression();
    }
    
    Lexer lexer(expression, base);
    auto tokenize_result = lexer.tokenize();
    
    if (!tokenize_result) {
        return tokenize_result.error();
    }
    
    tokens_ = std::move(tokenize_result.value());
    current_pos_ = 0;
    
    auto result = parse_expression();
    
    if (!result) {
        return result;
    }
    
    if (!check(TokenType::End)) {
        return Error::syntax_error("Unexpected token after expression", current().position);
    }
    
    return result;
}

Result<void> ExpressionParser::validate(const std::string& expression, NumberBase base) {
    auto result = parse(expression, base);
    if (!result) {
        return result.error();
    }
    return Result<void>();
}

const Token& ExpressionParser::current() const {
    static Token end_token{TokenType::End, "", 0};
    if (current_pos_ >= tokens_.size()) {
        return end_token;
    }
    return tokens_[current_pos_];
}

const Token& ExpressionParser::peek() const {
    static Token end_token{TokenType::End, "", 0};
    if (current_pos_ + 1 >= tokens_.size()) {
        return end_token;
    }
    return tokens_[current_pos_ + 1];
}

void ExpressionParser::advance() {
    if (current_pos_ < tokens_.size()) {
        ++current_pos_;
    }
}

bool ExpressionParser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool ExpressionParser::check(TokenType type) const {
    return current().type == type;
}

Result<void> ExpressionParser::expect(TokenType type, const std::string& message) {
    if (!match(type)) {
        return Error::syntax_error(message, current().position);
    }
    return Result<void>();
}

std::optional<OperatorType> ExpressionParser::get_binary_operator() const {
    if (!check(TokenType::Operator)) {
        return std::nullopt;
    }
    
    const std::string& op = current().value;
    if (op == "~" || op == "!") {
        return std::nullopt;
    }
    
    return engine_.get_operator_type(op);
}

std::optional<OperatorType> ExpressionParser::get_unary_operator() const {
    if (!check(TokenType::Operator)) {
        return std::nullopt;
    }
    
    const std::string& op = current().value;
    
    if (op == "-") return OperatorType::UnaryMinus;
    if (op == "+") return OperatorType::UnaryPlus;
    if (op == "~" || op == "not") return OperatorType::BitwiseNot;
    if (op == "!") return OperatorType::LogicalNot;
    
    return std::nullopt;
}

int ExpressionParser::get_operator_precedence(OperatorType op) const {
    return get_precedence(op);
}

Result<Value> ExpressionParser::parse_expression(int min_precedence) {
    auto left_result = parse_unary();
    
    if (!left_result) {
        return left_result;
    }
    
    Value left = left_result.value();
    
    while (true) {
        auto op_type = get_binary_operator();
        
        if (!op_type) {
            break;
        }
        
        int precedence = get_operator_precedence(*op_type);
        
        if (precedence < min_precedence) {
            break;
        }
        
        advance();
        
        int next_min = is_right_associative(*op_type) ? precedence : precedence + 1;
        
        auto right_result = parse_expression(next_min);
        
        if (!right_result) {
            return right_result;
        }
        
        auto apply_result = engine_.apply_binary_operator(*op_type, left, right_result.value());
        
        if (!apply_result) {
            return apply_result;
        }
        
        left = apply_result.value();
    }
    
    return left;
}

Result<Value> ExpressionParser::parse_unary() {
    auto unary_op = get_unary_operator();
    
    if (unary_op) {
        advance();
        
        auto operand_result = parse_unary();
        
        if (!operand_result) {
            return operand_result;
        }
        
        return engine_.apply_unary_operator(*unary_op, operand_result.value());
    }
    
    return parse_primary();
}

Result<Value> ExpressionParser::parse_primary() {
    if (check(TokenType::LeftParen)) {
        return parse_parenthesized();
    }
    
    if (check(TokenType::Function)) {
        std::string name = current().value;
        advance();
        return parse_function_call(name);
    }
    
    if (check(TokenType::Number)) {
        const Token& tok = current();
        advance();
        
        const std::string& num_str = tok.value;
        
        if (num_str.find('.') != std::string::npos || 
            num_str.find('e') != std::string::npos || 
            num_str.find('E') != std::string::npos) {
            try {
                return Value(std::stod(num_str));
            } catch (...) {
                return Error::syntax_error("Invalid number", tok.position);
            }
        }
        
        NumberBase parse_base = NumberBase::Decimal;
        
        if (num_str.size() >= 2 && num_str[0] == '0') {
            char prefix = num_str[1];
            if (prefix == 'x' || prefix == 'X') {
                parse_base = NumberBase::Hexadecimal;
            } else if (prefix == 'b' || prefix == 'B') {
                parse_base = NumberBase::Binary;
            } else if (prefix == 'o' || prefix == 'O') {
                parse_base = NumberBase::Octal;
            }
        }
        
        auto result = CalculatorEngine::parse_number(num_str, parse_base);
        
        if (!result) {
            return result.error();
        }
        
        return Value(result.value());
    }
    
    return Error::syntax_error("Expected expression", current().position);
}

Result<Value> ExpressionParser::parse_parenthesized() {
    auto expect_result = expect(TokenType::LeftParen, "Expected '('");
    if (!expect_result) {
        return expect_result.error();
    }
    
    auto expr_result = parse_expression();
    if (!expr_result) {
        return expr_result;
    }
    
    expect_result = expect(TokenType::RightParen, "Expected ')'");
    if (!expect_result) {
        return expect_result.error();
    }
    
    return expr_result;
}

Result<Value> ExpressionParser::parse_function_call(const std::string& name) {
    auto func_type = engine_.get_function_type(name);
    
    if (!func_type) {
        return Error::unknown_function(name);
    }
    
    auto expect_result = expect(TokenType::LeftParen, "Expected '(' after function name");
    if (!expect_result) {
        return expect_result.error();
    }
    
    std::vector<Value> args;
    
    if (!check(TokenType::RightParen)) {
        auto arg_result = parse_expression();
        if (!arg_result) {
            return arg_result;
        }
        args.push_back(arg_result.value());
        
        while (match(TokenType::Comma)) {
            arg_result = parse_expression();
            if (!arg_result) {
                return arg_result;
            }
            args.push_back(arg_result.value());
        }
    }
    
    expect_result = expect(TokenType::RightParen, "Expected ')' after function arguments");
    if (!expect_result) {
        return expect_result.error();
    }
    
    return engine_.evaluate_function(*func_type, args);
}

} // namespace calc
