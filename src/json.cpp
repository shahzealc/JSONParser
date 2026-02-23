#include "json/json.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <limits>
#include <iomanip>

namespace json {

// ============================================================================
// Value Implementation
// ============================================================================

Value::Value() : type_(Type::Null) {}

Value::Value(bool b) : type_(Type::Boolean) {
    data_.boolean = b;
}

Value::Value(double num) : type_(Type::Number) {
    data_.number = num;
}

Value::Value(const std::string& str) : type_(Type::String) {
    data_.string_ptr = new std::string(str);
}

Value::Value(std::string&& str) : type_(Type::String) {
    data_.string_ptr = new std::string(std::move(str));
}

Value::Value(const char* str) : type_(Type::String) {
    data_.string_ptr = new std::string(str);
}

Value::Value(const Value& other) : type_(other.type_) {
    copy_from(other);
}

Value::Value(Value&& other) noexcept : type_(other.type_) {
    move_from(std::move(other));
}

Value::~Value() {
    cleanup();
}

Value& Value::operator=(const Value& other) {
    if (this != &other) {
        cleanup();
        type_ = other.type_;
        copy_from(other);
    }
    return *this;
}

Value& Value::operator=(Value&& other) noexcept {
    if (this != &other) {
        cleanup();
        type_ = other.type_;
        move_from(std::move(other));
    }
    return *this;
}

void Value::cleanup() {
    switch (type_) {
        case Type::String:
            delete data_.string_ptr;
            break;
        case Type::Array:
            delete data_.array_ptr;
            break;
        case Type::Object:
            delete data_.object_ptr;
            break;
        default:
            break;
    }
}

void Value::copy_from(const Value& other) {
    switch (type_) {
        case Type::Null:
        case Type::Boolean:
        case Type::Number:
            data_ = other.data_;
            break;
        case Type::String:
            data_.string_ptr = new std::string(*other.data_.string_ptr);
            break;
        case Type::Array:
            data_.array_ptr = new std::vector<Value>(*other.data_.array_ptr);
            break;
        case Type::Object:
            data_.object_ptr = new std::map<std::string, Value>(*other.data_.object_ptr);
            break;
    }
}

void Value::move_from(Value&& other) noexcept {
    data_ = other.data_;
    other.type_ = Type::Null;
}

bool Value::as_bool() const {
    if (type_ != Type::Boolean) {
        throw AccessError("Expected boolean, got " + std::string(type_ == Type::Null ? "null" : "other type"));
    }
    return data_.boolean;
}

double Value::as_number() const {
    if (type_ != Type::Number) {
        throw AccessError("Expected number, got " + std::string(type_ == Type::Null ? "null" : "other type"));
    }
    return data_.number;
}

const std::string& Value::as_string() const {
    if (type_ != Type::String) {
        throw AccessError("Expected string, got " + std::string(type_ == Type::Null ? "null" : "other type"));
    }
    return *data_.string_ptr;
}

size_t Value::array_size() const {
    if (type_ != Type::Array) {
        throw AccessError("Expected array, got " + std::string(type_ == Type::Null ? "null" : "other type"));
    }
    return data_.array_ptr->size();
}

bool Value::has_index(size_t idx) const {
    if (type_ != Type::Array) {
        return false;
    }
    return idx < data_.array_ptr->size();
}

Value& Value::at(size_t idx) {
    if (type_ != Type::Array) {
        throw AccessError("Expected array");
    }
    if (idx >= data_.array_ptr->size()) {
        throw AccessError("Array index out of bounds: " + std::to_string(idx));
    }
    return (*data_.array_ptr)[idx];
}

const Value& Value::at(size_t idx) const {
    if (type_ != Type::Array) {
        throw AccessError("Expected array");
    }
    if (idx >= data_.array_ptr->size()) {
        throw AccessError("Array index out of bounds: " + std::to_string(idx));
    }
    return (*data_.array_ptr)[idx];
}

Value& Value::operator[](size_t idx) {
    return at(idx);
}

const Value& Value::operator[](size_t idx) const {
    return at(idx);
}

void Value::push_back(const Value& v) {
    if (type_ != Type::Array) {
        throw AccessError("Expected array");
    }
    data_.array_ptr->push_back(v);
}

void Value::push_back(Value&& v) {
    if (type_ != Type::Array) {
        throw AccessError("Expected array");
    }
    data_.array_ptr->push_back(std::move(v));
}

bool Value::has_key(const std::string& key) const {
    if (type_ != Type::Object) {
        return false;
    }
    return data_.object_ptr->find(key) != data_.object_ptr->end();
}

Value& Value::at(const std::string& key) {
    if (type_ != Type::Object) {
        throw AccessError("Expected object");
    }
    auto it = data_.object_ptr->find(key);
    if (it == data_.object_ptr->end()) {
        throw AccessError("Key not found: " + key);
    }
    return it->second;
}

const Value& Value::at(const std::string& key) const {
    if (type_ != Type::Object) {
        throw AccessError("Expected object");
    }
    auto it = data_.object_ptr->find(key);
    if (it == data_.object_ptr->end()) {
        throw AccessError("Key not found: " + key);
    }
    return it->second;
}

Value& Value::operator[](const std::string& key) {
    if (type_ != Type::Object) {
        throw AccessError("Expected object");
    }
    return (*data_.object_ptr)[key];
}

const Value& Value::operator[](const std::string& key) const {
    return at(key);
}

Value Value::get(const std::string& key, const Value& default_val) const {
    if (type_ != Type::Object) {
        return default_val;
    }
    auto it = data_.object_ptr->find(key);
    if (it == data_.object_ptr->end()) {
        return default_val;
    }
    return it->second;
}

std::vector<std::string> Value::keys() const {
    if (type_ != Type::Object) {
        throw AccessError("Expected object");
    }
    std::vector<std::string> result;
    for (const auto& [key, _] : *data_.object_ptr) {
        result.push_back(key);
    }
    return result;
}

size_t Value::object_size() const {
    if (type_ != Type::Object) {
        throw AccessError("Expected object");
    }
    return data_.object_ptr->size();
}

std::string Value::to_string(bool pretty, int indent) const {
    std::string indent_str(indent * 2, ' ');
    std::string next_indent_str((indent + 1) * 2, ' ');
    
    switch (type_) {
        case Type::Null:
            return "null";
        case Type::Boolean:
            return data_.boolean ? "true" : "false";
        case Type::Number: {
            std::ostringstream oss;
            // Check if it's an integer
            if (std::floor(data_.number) == data_.number && 
                std::abs(data_.number) < 1e15) {
                oss << static_cast<long long>(data_.number);
            } else {
                oss << std::setprecision(17) << data_.number;
            }
            return oss.str();
        }
        case Type::String: {
            std::string result = "\"";
            for (char c : *data_.string_ptr) {
                switch (c) {
                    case '"': result += "\\\""; break;
                    case '\\': result += "\\\\"; break;
                    case '\b': result += "\\b"; break;
                    case '\f': result += "\\f"; break;
                    case '\n': result += "\\n"; break;
                    case '\r': result += "\\r"; break;
                    case '\t': result += "\\t"; break;
                    default:
                        if (c < 32) {
                            char buf[7];
                            snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                            result += buf;
                        } else {
                            result += c;
                        }
                }
            }
            result += "\"";
            return result;
        }
        case Type::Array: {
            if (data_.array_ptr->empty()) {
                return "[]";
            }
            std::string result = pretty ? "[\n" : "[";
            for (size_t i = 0; i < data_.array_ptr->size(); ++i) {
                if (pretty) {
                    result += next_indent_str;
                }
                result += (*data_.array_ptr)[i].to_string(pretty, indent + 1);
                if (i < data_.array_ptr->size() - 1) {
                    result += ",";
                }
                if (pretty) {
                    result += "\n";
                }
            }
            if (pretty) {
                result += indent_str;
            }
            result += "]";
            return result;
        }
        case Type::Object: {
            if (data_.object_ptr->empty()) {
                return "{}";
            }
            std::string result = pretty ? "{\n" : "{";
            size_t i = 0;
            for (const auto& [key, val] : *data_.object_ptr) {
                if (pretty) {
                    result += next_indent_str;
                }
                result += "\"" + key + "\"" + (pretty ? ": " : ":");
                result += val.to_string(pretty, indent + 1);
                if (i < data_.object_ptr->size() - 1) {
                    result += ",";
                }
                if (pretty) {
                    result += "\n";
                }
                ++i;
            }
            if (pretty) {
                result += indent_str;
            }
            result += "}";
            return result;
        }
    }
    return "";
}

Value Value::array() {
    Value v;
    v.type_ = Type::Array;
    v.data_.array_ptr = new std::vector<Value>();
    return v;
}

Value Value::object() {
    Value v;
    v.type_ = Type::Object;
    v.data_.object_ptr = new std::map<std::string, Value>();
    return v;
}

// ============================================================================
// Tokenizer Implementation
// ============================================================================

Parser::Tokenizer::Tokenizer(const std::string& input)
    : input_(input), position_(0), line_(1), column_(1), peek_valid_(false) {}

Parser::Tokenizer::TokenInfo Parser::Tokenizer::next_token() {
    if (peek_valid_) {
        peek_valid_ = false;
        return current_token_;
    }
    
    skip_whitespace();
    
    if (position_ >= input_.length()) {
        return {Token::EndOfInput, "", line_, column_};
    }
    
    char c = current_char();
    size_t token_line = line_;
    size_t token_column = column_;
    
    switch (c) {
        case '{': {
            advance();
            return {Token::LeftBrace, "{", token_line, token_column};
        }
        case '}': {
            advance();
            return {Token::RightBrace, "}", token_line, token_column};
        }
        case '[': {
            advance();
            return {Token::LeftBracket, "[", token_line, token_column};
        }
        case ']': {
            advance();
            return {Token::RightBracket, "]", token_line, token_column};
        }
        case ':': {
            advance();
            return {Token::Colon, ":", token_line, token_column};
        }
        case ',': {
            advance();
            return {Token::Comma, ",", token_line, token_column};
        }
        case '"':
            return read_string();
        case 't':
        case 'f':
        case 'n': {
            if (input_.substr(position_, 4) == "true") {
                position_ += 4;
                column_ += 4;
                return {Token::True, "true", token_line, token_column};
            }
            if (input_.substr(position_, 5) == "false") {
                position_ += 5;
                column_ += 5;
                return {Token::False, "false", token_line, token_column};
            }
            if (input_.substr(position_, 4) == "null") {
                position_ += 4;
                column_ += 4;
                return {Token::Null, "null", token_line, token_column};
            }
            return {Token::Invalid, "", token_line, token_column};
        }
        case '-':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            return read_number();
        default:
            return {Token::Invalid, "", token_line, token_column};
    }
}

Parser::Tokenizer::TokenInfo Parser::Tokenizer::peek_token() {
    if (!peek_valid_) {
        size_t saved_pos = position_;
        size_t saved_line = line_;
        size_t saved_col = column_;
        
        current_token_ = next_token();
        peek_valid_ = true;
        
        position_ = saved_pos;
        line_ = saved_line;
        column_ = saved_col;
    }
    return current_token_;
}

void Parser::Tokenizer::skip_whitespace() {
    while (position_ < input_.length()) {
        char c = current_char();
        if (c == ' ' || c == '\t' || c == '\r') {
            advance();
        } else if (c == '\n') {
            advance();
            ++line_;
            column_ = 1;
        } else {
            break;
        }
    }
}

char Parser::Tokenizer::current_char() const {
    if (position_ >= input_.length()) return '\0';
    return input_[position_];
}

char Parser::Tokenizer::peek_char() const {
    if (position_ + 1 >= input_.length()) return '\0';
    return input_[position_ + 1];
}

void Parser::Tokenizer::advance() {
    if (position_ < input_.length()) {
        ++position_;
        ++column_;
    }
}

Parser::Tokenizer::TokenInfo Parser::Tokenizer::read_string() {
    size_t token_line = line_;
    size_t token_column = column_;
    
    advance();  // Skip opening quote
    std::string value;
    
    while (position_ < input_.length() && current_char() != '"') {
        if (current_char() == '\\') {
            advance();
            if (position_ >= input_.length()) {
                return {Token::Invalid, "", token_line, token_column};
            }
            
            char escape_char = current_char();
            switch (escape_char) {
                case '"': value += '"'; break;
                case '\\': value += '\\'; break;
                case '/': value += '/'; break;
                case 'b': value += '\b'; break;
                case 'f': value += '\f'; break;
                case 'n': value += '\n'; break;
                case 'r': value += '\r'; break;
                case 't': value += '\t'; break;
                case 'u': {
                    advance();
                    std::string hex;
                    for (int i = 0; i < 4 && position_ < input_.length(); ++i) {
                        hex += current_char();
                        advance();
                    }
                    --position_;  // Back up one since advance will happen at end
                    --column_;
                    
                    if (hex.length() == 4) {
                        unsigned int code = std::stoul(hex, nullptr, 16);
                        if (code <= 0x7F) {
                            value += static_cast<char>(code);
                        } else if (code <= 0x7FF) {
                            value += static_cast<char>(0xC0 | (code >> 6));
                            value += static_cast<char>(0x80 | (code & 0x3F));
                        } else {
                            value += static_cast<char>(0xE0 | (code >> 12));
                            value += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                            value += static_cast<char>(0x80 | (code & 0x3F));
                        }
                    }
                    break;
                }
                default:
                    return {Token::Invalid, "", token_line, token_column};
            }
            advance();
        } else {
            value += current_char();
            advance();
        }
    }
    
    if (position_ >= input_.length()) {
        return {Token::Invalid, "", token_line, token_column};
    }
    
    advance();  // Skip closing quote
    return {Token::String, value, token_line, token_column};
}

Parser::Tokenizer::TokenInfo Parser::Tokenizer::read_number() {
    size_t token_line = line_;
    size_t token_column = column_;
    std::string value;
    
    // Optional minus
    if (current_char() == '-') {
        value += current_char();
        advance();
    }
    
    // Integer part
    if (current_char() == '0') {
        value += current_char();
        advance();
    } else if (current_char() >= '1' && current_char() <= '9') {
        while (current_char() >= '0' && current_char() <= '9') {
            value += current_char();
            advance();
        }
    } else {
        return {Token::Invalid, "", token_line, token_column};
    }
    
    // Decimal part
    if (current_char() == '.') {
        value += current_char();
        advance();
        if (current_char() < '0' || current_char() > '9') {
            return {Token::Invalid, "", token_line, token_column};
        }
        while (current_char() >= '0' && current_char() <= '9') {
            value += current_char();
            advance();
        }
    }
    
    // Exponent part
    if (current_char() == 'e' || current_char() == 'E') {
        value += current_char();
        advance();
        if (current_char() == '+' || current_char() == '-') {
            value += current_char();
            advance();
        }
        if (current_char() < '0' || current_char() > '9') {
            return {Token::Invalid, "", token_line, token_column};
        }
        while (current_char() >= '0' && current_char() <= '9') {
            value += current_char();
            advance();
        }
    }
    
    return {Token::Number, value, token_line, token_column};
}

// ============================================================================
// Parser Implementation
// ============================================================================

Parser::Parser(const std::string& input) : tokenizer_(input) {}

Value Parser::parse(const std::string& json_string) {
    Parser parser(json_string);
    return parser.parse_value();
}

Value Parser::parse_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw ParseError("Failed to open file: " + filepath, 0, 0);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    return parse(buffer.str());
}

Value Parser::parse_stdin() {
    std::string json;
    std::string line;
    while (std::getline(std::cin, line)) {
        json += line + "\n";
    }
    return parse(json);
}

std::string Parser::validate(const std::string& json_string) {
    try {
        parse(json_string);
        return "";
    } catch (const ParseError& e) {
        return e.what();
    }
}

Value Parser::parse_value() {
    auto token = tokenizer_.next_token();
    
    switch (token.type) {
        case Tokenizer::Token::LeftBrace:
            return parse_object();
        case Tokenizer::Token::LeftBracket:
            return parse_array();
        case Tokenizer::Token::String:
            return Value(token.value);
        case Tokenizer::Token::Number:
            return Value(std::stod(token.value));
        case Tokenizer::Token::True:
            return Value(true);
        case Tokenizer::Token::False:
            return Value(false);
        case Tokenizer::Token::Null:
            return Value();
        default:
            throw make_error("Unexpected token");
    }
}

Value Parser::parse_object() {
    Value obj = Value::object();
    auto token = tokenizer_.next_token();
    
    // Check for empty object
    if (token.type == Tokenizer::Token::RightBrace) {
        return obj;
    }
    
    // First key-value pair
    if (token.type != Tokenizer::Token::String) {
        throw make_error("Expected string key in object");
    }
    
    std::string key = token.value;
    expect_token(Tokenizer::Token::Colon);
    obj[key] = parse_value();
    
    // Subsequent key-value pairs
    while (true) {
        token = tokenizer_.next_token();
        
        if (token.type == Tokenizer::Token::RightBrace) {
            break;
        } else if (token.type == Tokenizer::Token::Comma) {
            token = tokenizer_.next_token();
            if (token.type != Tokenizer::Token::String) {
                throw make_error("Expected string key after comma in object");
            }
            key = token.value;
            expect_token(Tokenizer::Token::Colon);
            obj[key] = parse_value();
        } else {
            throw make_error("Expected ',' or '}' in object");
        }
    }
    
    return obj;
}

Value Parser::parse_array() {
    Value arr = Value::array();
    auto token = tokenizer_.next_token();
    
    // Check for empty array
    if (token.type == Tokenizer::Token::RightBracket) {
        return arr;
    }
    
    // We already consumed a token, but parse_value expects to consume one
    // So we need to handle the first element specially
    auto temp = token;
    
    // Process the first element based on the token we already have
    if (temp.type == Tokenizer::Token::LeftBrace) {
        arr.push_back(parse_object());
    } else if (temp.type == Tokenizer::Token::LeftBracket) {
        arr.push_back(parse_array());
    } else if (temp.type == Tokenizer::Token::String) {
        arr.push_back(Value(temp.value));
    } else if (temp.type == Tokenizer::Token::Number) {
        arr.push_back(Value(std::stod(temp.value)));
    } else if (temp.type == Tokenizer::Token::True) {
        arr.push_back(Value(true));
    } else if (temp.type == Tokenizer::Token::False) {
        arr.push_back(Value(false));
    } else if (temp.type == Tokenizer::Token::Null) {
        arr.push_back(Value());
    } else {
        throw make_error("Unexpected token in array");
    }
    
    // Subsequent elements
    while (true) {
        token = tokenizer_.next_token();
        
        if (token.type == Tokenizer::Token::RightBracket) {
            break;
        } else if (token.type == Tokenizer::Token::Comma) {
            arr.push_back(parse_value());
        } else {
            throw make_error("Expected ',' or ']' in array");
        }
    }
    
    return arr;
}

void Parser::expect_token(Tokenizer::Token expected) {
    auto token = tokenizer_.next_token();
    if (token.type != expected) {
        throw make_error("Unexpected token");
    }
}

ParseError Parser::make_error(const std::string& message) {
    auto token = tokenizer_.peek_token();
    return ParseError(message, token.line, token.column);
}

}  // namespace json
