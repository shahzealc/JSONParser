# C++20 JSON Parser

A production-level, intermediate-complexity JSON parser written in modern C++20 with comprehensive validation and safe access patterns.

## Features

### Input Methods
- **File parsing**: Load JSON from filesystem
- **String parsing**: Parse JSON from C++ strings
- **stdin parsing**: Read JSON from standard input
- **Validation**: Validate JSON syntax without full parsing

### Validation (Step 1)
- **Syntactic validation**: Complete RFC 7159 JSON spec compliance
- **Clear error messages**: Line and column information for debugging
- **Error recovery**: Detailed error reporting with parse context
- **Type checking**: Safe type validation before access

### Safe Access (Step 2)
- **Type-safe access**: Before accessing values, validate types
- **Bounds checking**: Array and object access with validation
- **Default values**: Safe fallback for missing keys
- **Helper functions**: Comprehensive utility methods
- **Navigation**: Easy traversal of nested structures

## Building

### Prerequisites
- C++20 capable compiler (GCC 10+, Clang 11+, MSVC 2019+)
- CMake 3.20+

### Build Instructions

```bash
cd JSON-Parser
mkdir build
cd build
cmake ..
cmake --build .
```

### Run Example

```bash
./example
```

## Usage Examples

### Basic Parsing

```cpp
#include "json/json.h"
#include <iostream>

int main() {
    std::string json_str = R"({
        "name": "John",
        "age": 30,
        "active": true
    })";
    
    try {
        // Parse and validate in one step
        json::Value data = json::Parser::parse(json_str);
        
        // Safe access with type checking
        std::cout << "Name: " << data["name"].as_string() << std::endl;
        std::cout << "Age: " << data["age"].as_number() << std::endl;
        std::cout << "Active: " << data["active"].as_bool() << std::endl;
        
    } catch (const json::ParseError& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    return 0;
}
```

### File Input

```cpp
try {
    json::Value config = json::Parser::parse_file("config.json");
    // Use the parsed data
} catch (const json::ParseError& e) {
    std::cerr << "Failed to parse config: " << e.what() << std::endl;
}
```

### stdin Input

```cpp
std::cout << "Enter JSON:" << std::endl;
try {
    json::Value data = json::Parser::parse_stdin();
    std::cout << "Valid JSON!" << std::endl;
} catch (const json::ParseError& e) {
    std::cerr << "Invalid JSON: " << e.what() << std::endl;
}
```

### Type Checking

```cpp
json::Value data = json::Parser::parse(json_str);

// Type checking before access
if (data["age"].is_number()) {
    int age = static_cast<int>(data["age"].as_number());
    // Safe to use age
}

// Safe access with defaults
json::Value email = data.get("email", json::Value("unknown@example.com"));
std::cout << "Email: " << email.as_string() << std::endl;
```

### Navigation

```cpp
json::Value data = json::Parser::parse(json_str);

// Access nested structures
std::string city = data["user"]["address"]["city"].as_string();

// Check existence before access
if (data.has_key("user")) {
    auto user = data["user"];
    if (user.is_object()) {
        auto keys = user.keys();
        for (const auto& key : keys) {
            std::cout << key << std::endl;
        }
    }
}
```

### Array Access

```cpp
json::Value data = json::Parser::parse(json_str);

auto& items = data["items"];
for (size_t i = 0; i < items.array_size(); ++i) {
    std::cout << items[i].as_string() << std::endl;
}

// Modify arrays
json::Value new_item("new_value");
items.push_back(new_item);
```

### Validation

```cpp
// Validate without parsing
std::string error = json::Parser::validate(user_input);
if (error.empty()) {
    std::cout << "Valid JSON!" << std::endl;
} else {
    std::cout << "Invalid: " << error << std::endl;
}
```

### Pretty Printing

```cpp
json::Value data = json::Parser::parse(json_str);

// Compact output
std::cout << data.to_string(false) << std::endl;

// Pretty output with indentation
std::cout << data.to_string(true) << std::endl;
```

## API Reference

### Parsing Functions

| Function | Description |
|----------|-------------|
| `Value parse(const std::string&)` | Parse JSON string |
| `Value parse_file(const std::string&)` | Parse JSON from file |
| `Value parse_stdin()` | Parse JSON from stdin |
| `std::string validate(const std::string&)` | Validate without parsing |

### Type Information

| Method | Returns |
|--------|---------|
| `type()` | `Type` enum |
| `is_null()` | `bool` |
| `is_bool()` | `bool` |
| `is_number()` | `bool` |
| `is_string()` | `bool` |
| `is_array()` | `bool` |
| `is_object()` | `bool` |

### Safe Getters

| Method | Throws | Returns |
|--------|--------|---------|
| `as_bool()` | `AccessError` | `bool` |
| `as_number()` | `AccessError` | `double` |
| `as_string()` | `AccessError` | `const std::string&` |

### Array Methods

| Method | Purpose |
|--------|---------|
| `array_size()` | Get array length |
| `has_index(size_t)` | Check index validity |
| `at(size_t)` / `operator[]` | Access element |
| `push_back(const Value&)` | Add element |

### Object Methods

| Method | Purpose |
|--------|---------|
| `object_size()` | Get object size |
| `has_key(const std::string&)` | Check key existence |
| `at(const std::string&)` / `operator[]` | Access value |
| `get(const std::string&, const Value&)` | Access with default |
| `keys()` | Get all keys |

### Output Methods

| Method | Purpose |
|--------|---------|
| `to_string(bool, int)` | Convert to string (pretty-print) |

### Static Helpers

| Method | Purpose |
|--------|---------|
| `Value::array()` | Create empty array |
| `Value::object()` | Create empty object |

## Exception Handling

### ParseError
Thrown during JSON parsing when syntax is invalid.

```cpp
try {
    json::Value data = json::Parser::parse(user_input);
} catch (const json::ParseError& e) {
    std::cerr << e.what() << std::endl;  // "Parse error at line X, column Y: ..."
    std::cerr << "Line: " << e.line() << std::endl;
    std::cerr << "Column: " << e.column() << std::endl;
}
```

### AccessError
Thrown when accessing values with wrong types or missing keys.

```cpp
try {
    int value = data["string_field"].as_number();  // Throws if not a number
} catch (const json::AccessError& e) {
    std::cerr << "Type mismatch: " << e.what() << std::endl;
}
```

## Examples

See `examples/main.cpp` for comprehensive demonstrations of:
- Basic parsing
- Nested object navigation
- Array manipulation
- Validation examples
- Safe access patterns
- Pretty printing
- File I/O

Run with:
```bash
./example
./example --interactive  # For stdin mode
```
