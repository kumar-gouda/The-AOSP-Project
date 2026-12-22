cmake_minimum_required(VERSION 3.15)
project(CppOnramp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CABINSENSE_WERROR "Treat compiler warnings as errors" ON)
set(CABINSENSE_SANITIZER "NONE" CACHE STRING "Sanitizer mode: NONE | ASAN_UBSAN | TSAN")
set_property(CACHE CABINSENSE_SANITIZER PROPERTY STRINGS NONE ASAN_UBSAN TSAN)

find_package(Threads REQUIRED)
enable_testing()

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set(ONRAMP_WARN_FLAGS -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    if (CABINSENSE_WERROR)
        list(APPEND ONRAMP_WARN_FLAGS -Werror)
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

set(ONRAMP_EXERCISES
    01_stack_heap_raii
    02_pointers_refs_const
    03_smart_pointers
    04_mutex_and_cv
    05_no_exceptions_result
)

foreach(ex IN LISTS ONRAMP_EXERCISES)
    add_executable(${ex} src/${ex}.cpp)
    target_compile_options(${ex} PRIVATE ${ONRAMP_WARN_FLAGS})
    target_link_libraries(${ex} PRIVATE Threads::Threads)
    # Match AOSP HAL/native daemon conventions: verify 05 compiles with -fno-exceptions
    if (ex STREQUAL "05_no_exceptions_result" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${ex} PRIVATE -fno-exceptions)
    endif()
    add_test(NAME ${ex} COMMAND ${ex})
endforeach()
