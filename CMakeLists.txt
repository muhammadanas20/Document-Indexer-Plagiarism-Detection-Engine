cmake_minimum_required(VERSION 3.16)
project(document_indexer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

add_executable(plag-detect src/main.cpp)
target_include_directories(plag-detect PRIVATE src)

enable_testing()
add_executable(test_all tests/test_all.cpp)
target_include_directories(test_all PRIVATE src)
target_compile_definitions(test_all PRIVATE SAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/samples/students")
add_test(NAME test_all COMMAND test_all)
