cmake_minimum_required(VERSION 3.15)
project(CabinSenseCpp20Core VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CABINSENSE_WERROR "Treat compiler warnings as errors" ON)
set(CABINSENSE_SANITIZER "NONE" CACHE STRING "Sanitizer mode: NONE | ASAN_UBSAN | TSAN")
set_property(CACHE CABINSENSE_SANITIZER PROPERTY STRINGS NONE ASAN_UBSAN TSAN)

find_package(Threads REQUIRED)

# Header-only core library
add_library(cabinsense_core INTERFACE)
target_include_directories(cabinsense_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(cabinsense_core INTERFACE Threads::Threads)
add_library(ring_buffer ALIAS cabinsense_core)

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cabinsense_core INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wnon-virtual-dtor
        -Wold-style-cast
    )
    if (CABINSENSE_WERROR)
        target_compile_options(cabinsense_core INTERFACE -Werror)
    endif()

    if (CABINSENSE_SANITIZER STREQUAL "ASAN_UBSAN")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address,undefined)
    elseif (CABINSENSE_SANITIZER STREQUAL "TSAN")
        add_compile_options(-fsanitize=thread -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=thread)
    elseif (NOT CABINSENSE_SANITIZER STREQUAL "NONE")
        message(FATAL_ERROR "Invalid CABINSENSE_SANITIZER='${CABINSENSE_SANITIZER}'. Use NONE, ASAN_UBSAN, or TSAN.")
    endif()
endif()

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP true
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(test_ring_buffer tests/test_ring_buffer.cpp)
target_link_libraries(test_ring_buffer PRIVATE cabinsense_core GTest::gtest_main)

add_executable(test_listener_registry tests/test_listener_registry.cpp)
target_link_libraries(test_listener_registry PRIVATE cabinsense_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(test_ring_buffer)
gtest_discover_tests(test_listener_registry)
