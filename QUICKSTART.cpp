// Quick Start Guide for C++20 JSON Parser

#include "json/json.h"
#include <iostream>

int main() {
    // ===== EXAMPLE 1: Basic Parsing =====
    std::cout << "Example 1: Basic Parsing\n";
    std::string json_str = R"({"name":"John","age":30})";
    json::Value data;
    try {
        data = json::Parser::parse(json_str);
        std::cout << "Name: " << data["name"].as_string() << "\n";
        std::cout << "Age: " << static_cast<int>(data["age"].as_number()) << "\n\n";
    } catch (const json::ParseError& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }

    // ===== EXAMPLE 2: Type Checking =====
    std::cout << "Example 2: Type Checking\n";
    if (data["name"].is_string()) {
        std::cout << "name is a string\n";
    }
    if (data["age"].is_number()) {
        std::cout << "age is a number\n\n";
    }

    // ===== EXAMPLE 3: Array Access =====
    std::cout << "Example 3: Array Access\n";
    json::Value arr_json = json::Parser::parse(R"({"items":[1,2,3]})");
    auto& items = arr_json["items"];
    std::cout << "Array size: " << items.array_size() << "\n";
    for (size_t i = 0; i < items.array_size(); ++i) {
        std::cout << "  Item " << i << ": " << static_cast<int>(items[i].as_number()) << "\n";
    }
    std::cout << "\n";

    // ===== EXAMPLE 4: Nested Navigation =====
    std::cout << "Example 4: Nested Navigation\n";
    json::Value nested = json::Parser::parse(R"({
        "user": {
            "profile": {
                "name": "Alice",
                "email": "alice@example.com"
            }
        }
    })");
    
    std::cout << "User email: " << nested["user"]["profile"]["email"].as_string() << "\n\n";

    // ===== EXAMPLE 5: Safe Access with Defaults =====
    std::cout << "Example 5: Safe Access with Defaults\n";
    json::Value default_val("unknown@example.com");
    auto email = data.get("email", default_val);
    std::cout << "Email: " << email.as_string() << "\n\n";

    // ===== EXAMPLE 6: Creating and Modifying JSON =====
    std::cout << "Example 6: Creating and Modifying JSON\n";
    json::Value person = json::Value::object();
    person["name"] = json::Value("Bob");
    person["age"] = json::Value(25.0);
    person["active"] = json::Value(true);
    
    std::cout << "Created person:\n";
    std::cout << person.to_string(true) << "\n\n";

    // ===== EXAMPLE 7: Pretty Printing =====
    std::cout << "Example 7: Pretty Printing\n";
    std::cout << data.to_string(true) << "\n\n";

    // ===== EXAMPLE 8: Validation =====
    std::cout << "Example 8: Validation\n";
    std::string invalid_json = R"({invalid json})";
    std::string error = json::Parser::validate(invalid_json);
    if (!error.empty()) {
        std::cout << "Validation error: " << error << "\n";
    }

    return 0;
}
