#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <concepts>

namespace json {

// Forward declarations
class Value;
class Parser;

/**
 * JSON parsing and safe access library
 * C++20 compliant
 */

// Exception types for clear error reporting
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& message, size_t line, size_t column)
        : std::runtime_error(format_message(message, line, column)),
          line_(line), column_(column) {}
    
    size_t line() const { return line_; }
    size_t column() const { return column_; }
    
private:
    size_t line_;
    size_t column_;
    
    static std::string format_message(const std::string& msg, size_t line, size_t col) {
        return "Parse error at line " + std::to_string(line) + ", column " + 
               std::to_string(col) + ": " + msg;
    }
};

class AccessError : public std::runtime_error {
public:
    AccessError(const std::string& message) 
        : std::runtime_error("Access error: " + message) {}
};

// Type enumeration
enum class Type {
    Null,
    Boolean,
    Number,
    String,
    Array,
    Object
};

/**
 * Value class - represents any JSON value
 * Provides safe access methods and type checking
 */
class Value {
public:
    // Constructors
    Value();  // null
    explicit Value(bool b);
    explicit Value(double num);
    explicit Value(const std::string& str);
    explicit Value(std::string&& str);
    explicit Value(const char* str);  // For string literals
    Value(const Value& other);
    Value(Value&& other) noexcept;
    
    ~Value();
    
    Value& operator=(const Value& other);
    Value& operator=(Value&& other) noexcept;
    
    // Type checking
    Type type() const { return type_; }
    bool is_null() const { return type_ == Type::Null; }
    bool is_bool() const { return type_ == Type::Boolean; }
    bool is_number() const { return type_ == Type::Number; }
    bool is_string() const { return type_ == Type::String; }
    bool is_array() const { return type_ == Type::Array; }
    bool is_object() const { return type_ == Type::Object; }
    
    // Safe getters - return optional or throw
    bool as_bool() const;
    double as_number() const;
    const std::string& as_string() const;
    
    // Array access
    size_t array_size() const;
    bool has_index(size_t idx) const;
    Value& at(size_t idx);
    const Value& at(size_t idx) const;
    Value& operator[](size_t idx);
    const Value& operator[](size_t idx) const;
    
    // Add element to array
    void push_back(const Value& v);
    void push_back(Value&& v);
    
    // Object access
    bool has_key(const std::string& key) const;
    Value& at(const std::string& key);
    const Value& at(const std::string& key) const;
    Value& operator[](const std::string& key);
    const Value& operator[](const std::string& key) const;
    
    // Get with default value
    Value get(const std::string& key, const Value& default_val) const;
    
    // Object keys
    std::vector<std::string> keys() const;
    size_t object_size() const;
    
    // Conversion to string
    std::string to_string(bool pretty = false, int indent = 0) const;
    
    // Create array
    static Value array();
    
    // Create object
    static Value object();
    
private:
    Type type_;
    
    union Data {
        bool boolean;
        double number;
        std::string* string_ptr;
        std::vector<Value>* array_ptr;
        std::map<std::string, Value>* object_ptr;
        
        Data() {}
        ~Data() {}
    } data_;
    
    void cleanup();
    void copy_from(const Value& other);
    void move_from(Value&& other) noexcept;
    
    friend class Parser;
};

/**
 * Parser class - handles JSON parsing and validation
 */
class Parser {
public:
    /**
     * Parse JSON from string
     * Throws ParseError if validation fails
     */
    static Value parse(const std::string& json_string);
    
    /**
     * Parse JSON from file
     * Throws ParseError if validation fails or file cannot be read
     */
    static Value parse_file(const std::string& filepath);
    
    /**
     * Parse JSON from stdin
     * Throws ParseError if validation fails
     */
    static Value parse_stdin();
    
    /**
     * Validate JSON without parsing
     * Returns error message if invalid, empty string if valid
     */
    static std::string validate(const std::string& json_string);
    
private:
    class Tokenizer {
    public:
        enum class Token {
            LeftBrace,      // {
            RightBrace,     // }
            LeftBracket,    // [
            RightBracket,   // ]
            Colon,          // :
            Comma,          // ,
            String,
            Number,
            True,
            False,
            Null,
            EndOfInput,
            Invalid
        };
        
        struct TokenInfo {
            Token type;
            std::string value;
            size_t line;
            size_t column;
        };
        
        Tokenizer(const std::string& input);
        TokenInfo next_token();
        TokenInfo peek_token();
        
    private:
        const std::string& input_;
        size_t position_;
        size_t line_;
        size_t column_;
        TokenInfo current_token_;
        bool peek_valid_;
        
        void skip_whitespace();
        char current_char() const;
        char peek_char() const;
        void advance();
        TokenInfo read_string();
        TokenInfo read_number();
        std::string unescape_string(const std::string& str);
    };
    
    Parser(const std::string& input);
    
    Value parse_value();
    Value parse_object();
    Value parse_array();
    void expect_token(Tokenizer::Token expected);
    
    Tokenizer tokenizer_;
    
    ParseError make_error(const std::string& message);
};

}  // namespace json
