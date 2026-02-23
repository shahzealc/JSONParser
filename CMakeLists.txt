cmake_minimum_required(VERSION 3.20)
project(json_parser 
    VERSION 1.0.0
    DESCRIPTION "Production-level C++20 JSON parser with validation and safe access"
    LANGUAGES CXX
)

# Library
add_library(json_parser 
    src/json.cpp
)

target_include_directories(json_parser PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(json_parser PUBLIC cxx_std_20)

# Set standard library features
if(MSVC)
    target_compile_options(json_parser PRIVATE /W4 /WX)
else()
    target_compile_options(json_parser PRIVATE -Wall -Wextra -Werror -pedantic)
endif()

# Example executable
add_executable(example examples/main.cpp)
target_link_libraries(example json_parser)
target_compile_features(example PRIVATE cxx_std_20)

# Test executable
add_executable(test_json_parser tests/test_json_parser.cpp)
target_link_libraries(test_json_parser json_parser)
target_compile_features(test_json_parser PRIVATE cxx_std_20)

enable_testing()
add_test(NAME JSONParserTests COMMAND test_json_parser)
