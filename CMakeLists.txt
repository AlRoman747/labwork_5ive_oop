cmake_minimum_required(VERSION 3.20)
project(oop_lab5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_ASAN "Build with AddressSanitizer" ON)

# Google Test: use the system installation or download it if unavailable.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

if(MSVC)
    add_compile_options(/W4 /utf-8)
    if(ENABLE_ASAN)
        add_compile_options(/fsanitize=address)
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(ENABLE_ASAN)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

add_library(lab5_lib
    src/bst.cpp
    src/criterion.cpp
    src/document.cpp
    src/selection.cpp
)

target_include_directories(lab5_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
# Tests are the only executable target; GTest provides main().
enable_testing()
add_executable(lab5_tests tests/tests.cpp)
target_link_libraries(lab5_tests PRIVATE lab5_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(lab5_tests)
