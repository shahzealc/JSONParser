// Comprehensive Test Suite for JSON Parser

#include "json/json.h"
#include <iostream>
#include <cassert>
#include <vector>

void test_basic_types() {
    std::cout << "Testing basic types...\n";
    
    // Test numbers
    json::Value num = json::Parser::parse("42.5");
    assert(num.is_number());
    assert(num.as_number() == 42.5);
    
    // Test booleans
    json::Value t = json::Parser::parse("true");
    assert(t.is_bool());
    assert(t.as_bool() == true);
    
    json::Value f = json::Parser::parse("false");
    assert(f.is_bool());
    assert(f.as_bool() == false);
    
    // Test null
    json::Value n = json::Parser::parse("null");
    assert(n.is_null());
    
    // Test string
    json::Value s = json::Parser::parse(R"("hello")");
    assert(s.is_string());
    assert(s.as_string() == "hello");
    
    std::cout << "  ✓ Basic types OK\n";
}

void test_arrays() {
    std::cout << "Testing arrays...\n";
    
    json::Value arr = json::Parser::parse("[1, 2, 3, \"four\", true, null]");
    assert(arr.is_array());
    assert(arr.array_size() == 6);
    
    assert(arr[0].as_number() == 1.0);
    assert(arr[3].as_string() == "four");
    assert(arr[4].as_bool() == true);
    assert(arr[5].is_null());
    
    // Test bounds checking
    try {
        arr.at(100);
        assert(false);  // Should throw
    } catch (const json::AccessError&) {
        // Expected
    }
    
    // Test empty array
    json::Value empty_arr = json::Parser::parse("[]");
    assert(empty_arr.array_size() == 0);
    
    std::cout << "  ✓ Arrays OK\n";
}

void test_objects() {
    std::cout << "Testing objects...\n";
    
    json::Value obj = json::Parser::parse(R"({
        "name": "test",
        "value": 123,
        "active": true
    })");
    
    assert(obj.is_object());
    assert(obj.object_size() == 3);
    assert(obj["name"].as_string() == "test");
    assert(obj["value"].as_number() == 123.0);
    assert(obj["active"].as_bool() == true);
    
    // Test key checking
    assert(obj.has_key("name"));
    assert(!obj.has_key("nonexistent"));
    
    // Test keys method
    auto keys = obj.keys();
    assert(keys.size() == 3);
    
    std::cout << "  ✓ Objects OK\n";
}

void test_nested_structures() {
    std::cout << "Testing nested structures...\n";
    
    json::Value nested = json::Parser::parse(R"({
        "level1": {
            "level2": {
                "level3": [1, 2, 3]
            }
        }
    })");
    
    auto& arr = nested["level1"]["level2"]["level3"];
    assert(arr.array_size() == 3);
    assert(arr[0].as_number() == 1.0);
    
    std::cout << "  ✓ Nested structures OK\n";
}

void test_validation() {
    std::cout << "Testing validation...\n";
    
    struct TestCase {
        std::string json;
        bool should_be_valid;
    };
    
    std::vector<TestCase> tests = {
        {"{}", true},
        {"[]", true},
        {"{\"key\": \"value\"}", true},
        {"[1, 2, 3]", true},
        {"{\"key\": [1, 2, 3]}", true},
        {"{key: \"value\"}", false},  // Unquoted key
        {"{'key': 'value'}", false},  // Single quotes
        {"{\"key\": \"value\"", false},  // Missing brace
        {"[1, 2, 3", false},  // Missing bracket
    };
    
    for (const auto& test : tests) {
        std::string error = json::Parser::validate(test.json);
        bool is_valid = error.empty();
        assert(is_valid == test.should_be_valid);
    }
    
    std::cout << "  ✓ Validation OK\n";
}

void test_escape_sequences() {
    std::cout << "Testing escape sequences...\n";
    
    // Test escaped quotes
    json::Value s1 = json::Parser::parse(R"("hello \"world\"")");
    assert(s1.as_string() == "hello \"world\"");
    
    // Test escaped backslash
    json::Value s2 = json::Parser::parse(R"("path\\to\\file")");
    assert(s2.as_string() == "path\\to\\file");
    
    // Test special characters
    json::Value s3 = json::Parser::parse(R"("line1\nline2")");
    assert(s3.as_string() == "line1\nline2");
    
    std::cout << "  ✓ Escape sequences OK\n";
}

void test_numbers() {
    std::cout << "Testing numbers...\n";
    
    // Integer
    assert(json::Parser::parse("42").as_number() == 42.0);
    
    // Negative
    assert(json::Parser::parse("-42").as_number() == -42.0);
    
    // Decimal
    assert(json::Parser::parse("3.14").as_number() == 3.14);
    
    // Scientific notation
    assert(json::Parser::parse("1e3").as_number() == 1000.0);
    assert(json::Parser::parse("1.5e2").as_number() == 150.0);
    
    std::cout << "  ✓ Numbers OK\n";
}

void test_error_reporting() {
    std::cout << "Testing error reporting...\n";
    
    try {
        json::Parser::parse("{invalid}");
        assert(false);
    } catch (const json::ParseError& e) {
        std::string msg = e.what();
        assert(msg.find("line") != std::string::npos);
        assert(msg.find("column") != std::string::npos);
        assert(e.line() > 0);
        assert(e.column() > 0);
    }
    
    std::cout << "  ✓ Error reporting OK\n";
}

void test_type_errors() {
    std::cout << "Testing type errors...\n";
    
    json::Value data = json::Parser::parse(R"({"num": 42, "str": "text"})");
    
    // Should throw when accessing wrong type
    try {
        data["num"].as_string();
        assert(false);
    } catch (const json::AccessError&) {
        // Expected
    }
    
    try {
        data["str"].as_number();
        assert(false);
    } catch (const json::AccessError&) {
        // Expected
    }
    
    std::cout << "  ✓ Type errors OK\n";
}

void test_modification() {
    std::cout << "Testing modification...\n";
    
    // Create and modify object
    json::Value obj = json::Value::object();
    obj["key1"] = json::Value("value1");
    obj["key2"] = json::Value(42.0);
    
    assert(obj.object_size() == 2);
    assert(obj["key1"].as_string() == "value1");
    assert(obj["key2"].as_number() == 42.0);
    
    // Create and modify array
    json::Value arr = json::Value::array();
    arr.push_back(json::Value(1.0));
    arr.push_back(json::Value(2.0));
    arr.push_back(json::Value("three"));
    
    assert(arr.array_size() == 3);
    assert(arr[2].as_string() == "three");
    
    std::cout << "  ✓ Modification OK\n";
}

void test_output_formats() {
    std::cout << "Testing output formats...\n";
    
    json::Value data = json::Parser::parse(R"({"name":"test","values":[1,2,3]})");
    
    // Compact format
    std::string compact = data.to_string(false);
    assert(!compact.empty());
    assert(compact.find('\n') == std::string::npos);
    
    // Pretty format
    std::string pretty = data.to_string(true);
    assert(!pretty.empty());
    assert(pretty.find('\n') != std::string::npos);
    
    // Should be able to re-parse output
    json::Value reparsed = json::Parser::parse(compact);
    assert(reparsed.is_object());
    
    std::cout << "  ✓ Output formats OK\n";
}

int main() {
    std::cout << "\n";
    std::cout << "=================================================\n";
    std::cout << "  C++20 JSON Parser - Comprehensive Test Suite\n";
    std::cout << "=================================================\n\n";
    
    try {
        test_basic_types();
        test_arrays();
        test_objects();
        test_nested_structures();
        test_validation();
        test_escape_sequences();
        test_numbers();
        test_error_reporting();
        test_type_errors();
        test_modification();
        test_output_formats();
        
        std::cout << "\n=================================================\n";
        std::cout << "  ✓ All tests passed!\n";
        std::cout << "=================================================\n\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << "\n\n";
        return 1;
    }
}
