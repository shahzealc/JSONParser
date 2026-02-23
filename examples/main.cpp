#include "json/json.h"
#include <iostream>
#include <string>
#include <fstream>

void print_header(const std::string& title) {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "  " << title << "\n";
    std::cout << std::string(60, '=') << "\n\n";
}

void example_basic_parsing() {
    print_header("Basic Parsing Example");
    
    std::string json_str = R"({
        "name": "John Doe",
        "age": 30,
        "is_active": true,
        "email": null,
        "hobbies": ["reading", "gaming", "coding"]
    })";
    
    std::cout << "Input JSON:\n" << json_str << "\n\n";
    
    try {
        json::Value data = json::Parser::parse(json_str);
        
        std::cout << "✓ JSON is syntactically valid\n\n";
        
        // Safe access
        std::cout << "Name: " << data["name"].as_string() << "\n";
        std::cout << "Age: " << static_cast<int>(data["age"].as_number()) << "\n";
        std::cout << "Is Active: " << (data["is_active"].as_bool() ? "yes" : "no") << "\n";
        std::cout << "Email: " << (data["email"].is_null() ? "null" : data["email"].as_string()) << "\n";
        
        std::cout << "\nHobbies:\n";
        auto& hobbies = data["hobbies"];
        for (size_t i = 0; i < hobbies.array_size(); ++i) {
            std::cout << "  - " << hobbies[i].as_string() << "\n";
        }
        
    } catch (const json::ParseError& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    }
}

void example_nested_objects() {
    print_header("Nested Objects & Navigation");
    
    std::string json_str = R"({
        "user": {
            "profile": {
                "first_name": "Jane",
                "last_name": "Smith",
                "location": {
                    "city": "New York",
                    "country": "USA"
                }
            }
        }
    })";
    
    try {
        json::Value data = json::Parser::parse(json_str);
        
        // Navigate nested structure
        std::string city = data["user"]["profile"]["location"]["city"].as_string();
        std::string country = data["user"]["profile"]["location"]["country"].as_string();
        
        std::cout << "City: " << city << "\n";
        std::cout << "Country: " << country << "\n";
        
        // Get all keys at a level
        std::cout << "\nKeys in profile:\n";
        auto profile_keys = data["user"]["profile"].keys();
        for (const auto& key : profile_keys) {
            std::cout << "  - " << key << "\n";
        }
        
    } catch (const json::ParseError& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    } catch (const json::AccessError& e) {
        std::cerr << "Access Error: " << e.what() << "\n";
    }
}

void example_arrays() {
    print_header("Array Manipulation");
    
    std::string json_str = R"({
        "products": [
            {"id": 1, "name": "Laptop", "price": 999.99},
            {"id": 2, "name": "Mouse", "price": 29.99},
            {"id": 3, "name": "Keyboard", "price": 79.99}
        ]
    })";
    
    try {
        json::Value data = json::Parser::parse(json_str);
        auto& products = data["products"];
        
        std::cout << "Products:\n";
        for (size_t i = 0; i < products.array_size(); ++i) {
            auto& product = products[i];
            std::cout << "  ID: " << static_cast<int>(product["id"].as_number())
                      << ", Name: " << product["name"].as_string()
                      << ", Price: $" << product["price"].as_number() << "\n";
        }
        
        // Add new product
        json::Value new_product = json::Value::object();
        new_product["id"] = json::Value(4.0);
        new_product["name"] = json::Value("Monitor");
        new_product["price"] = json::Value(299.99);
        products.push_back(new_product);
        
        std::cout << "\nAfter adding Monitor:\n";
        std::cout << data.to_string(true) << "\n";
        
    } catch (const json::ParseError& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    } catch (const json::AccessError& e) {
        std::cerr << "Access Error: " << e.what() << "\n";
    }
}

void example_validation() {
    print_header("Validation Examples");
    
    std::vector<std::pair<std::string, std::string>> test_cases = {
        {"Valid Empty Object", "{}"},
        {"Valid Array", "[1, 2, 3]"},
        {"Invalid - Missing Closing Brace", "{\"key\": \"value\""},
        {"Invalid - Unquoted Key", "{key: \"value\"}"},
        {"Invalid - Single Quote String", "{'key': 'value'}"},
        {"Invalid - Trailing Comma", "[1, 2, 3,]"}
    };
    
    for (const auto& [description, json_str] : test_cases) {
        std::string error = json::Parser::validate(json_str);
        std::cout << description << ": ";
        if (error.empty()) {
            std::cout << "✓ Valid\n";
        } else {
            std::cout << "✗ " << error << "\n";
        }
    }
}

void example_safe_access() {
    print_header("Safe Access with Defaults & Type Checking");
    
    std::string json_str = R"({"name": "Alice", "score": 95})";
    
    try {
        json::Value data = json::Parser::parse(json_str);
        
        // Safe access with default values (key doesn't exist)
        json::Value default_email = json::Value("not@provided.com");
        auto email = data.get("email", default_email);
        std::cout << "Email (with default): " << email.as_string() << "\n";
        
        // Type checking before access
        std::cout << "\nType checks:\n";
        std::cout << "name is string: " << (data["name"].is_string() ? "yes" : "no") << "\n";
        std::cout << "score is number: " << (data["score"].is_number() ? "yes" : "no") << "\n";
        std::cout << "score is boolean: " << (data["score"].is_bool() ? "yes" : "no") << "\n";
        
        // Safe key checking
        std::cout << "\nKey existence:\n";
        std::cout << "Has 'name': " << (data.has_key("name") ? "yes" : "no") << "\n";
        std::cout << "Has 'email': " << (data.has_key("email") ? "yes" : "no") << "\n";
        
        // Accessing with type check
        std::cout << "\nSafe access:\n";
        if (data["name"].is_string()) {
            std::cout << "Name: " << data["name"].as_string() << "\n";
        }
        if (data["score"].is_number()) {
            std::cout << "Score: " << static_cast<int>(data["score"].as_number()) << "\n";
        }
        
    } catch (const json::ParseError& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    } catch (const json::AccessError& e) {
        std::cerr << "Access Error: " << e.what() << "\n";
    }
}

void example_pretty_print() {
    print_header("Pretty Printing");
    
    std::string json_str = R"({"name":"Bob","data":[1,2,3],"active":true})";
    
    try {
        json::Value data = json::Parser::parse(json_str);
        
        std::cout << "Compact:\n" << data.to_string(false) << "\n\n";
        std::cout << "Pretty:\n" << data.to_string(true) << "\n";
        
    } catch (const json::ParseError& e) {
        std::cerr << "Parse Error: " << e.what() << "\n";
    }
}

void example_interactive_mode() {
    print_header("Interactive Mode - Parse from stdin");
    
    std::cout << "Enter JSON to parse (Ctrl+Z then Enter on Windows, or Ctrl+D on Linux):\n";
    
    try {
        json::Value data = json::Parser::parse_stdin();
        
        std::cout << "\n✓ Valid JSON!\n\n";
        std::cout << "Pretty printed:\n";
        std::cout << data.to_string(true) << "\n";
        
    } catch (const json::ParseError& e) {
        std::cerr << "✗ Parse Error: " << e.what() << "\n";
    }
}

void example_file_parsing() {
    print_header("File Parsing Example");
    
    // Create a sample JSON file
    std::string filename = "sample.json";
    std::ofstream file(filename);
    file << R"({
    "title": "Sample JSON File",
    "version": 1.0,
    "items": [
        {"id": 1, "value": "first"},
        {"id": 2, "value": "second"}
    ]
})";
    file.close();
    
    try {
        json::Value data = json::Parser::parse_file(filename);
        
        std::cout << "✓ Successfully loaded " << filename << "\n\n";
        std::cout << "Title: " << data["title"].as_string() << "\n";
        std::cout << "Version: " << data["version"].as_number() << "\n";
        std::cout << "Item count: " << data["items"].array_size() << "\n";
        
    } catch (const json::ParseError& e) {
        std::cerr << "✗ Error: " << e.what() << "\n";
    } catch (const json::AccessError& e) {
        std::cerr << "✗ Error: " << e.what() << "\n";
    }
}

int main(int argc, char* argv[]) {
    std::cout << "\n" << std::string(60, '#') << "\n";
    std::cout << "  C++20 JSON Parser - Comprehensive Demo\n";
    std::cout << std::string(60, '#') << "\n";
    
    // Run examples
    example_basic_parsing();
    example_nested_objects();
    example_arrays();
    example_validation();
    example_safe_access();
    example_pretty_print();
    example_file_parsing();
    
    std::cout << "\n" << std::string(60, '#') << "\n";
    std::cout << "  Demo Complete!\n";
    std::cout << std::string(60, '#') << "\n\n";
    
    // Interactive mode if requested
    if (argc > 1 && std::string(argv[1]) == "--interactive") {
        example_interactive_mode();
    }
    
    return 0;
}
