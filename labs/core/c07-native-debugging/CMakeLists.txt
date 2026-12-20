cmake_minimum_required(VERSION 3.15)
project(CabinSenseNativeDebugging VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CABINSENSE_WERROR "Treat compiler warnings as errors" ON)
set(CABINSENSE_SANITIZER "NONE" CACHE STRING "Sanitizer mode: NONE | ASAN_UBSAN | TSAN")
set_property(CACHE CABINSENSE_SANITIZER PROPERTY STRINGS NONE ASAN_UBSAN TSAN)

find_package(Threads REQUIRED)

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wnon-virtual-dtor
        -Wold-style-cast
    )
    if (CABINSENSE_WERROR)
        add_compile_options(-Werror)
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

set(DEBUG_TARGETS
    uaf_target
    uaf_fixed
    deadlock_target
    deadlock_fixed
    dangling_callback_target
    dangling_callback_fixed
)

foreach(tgt IN LISTS DEBUG_TARGETS)
    add_executable(${tgt} "src/${tgt}.cpp")
    target_link_libraries(${tgt} PRIVATE Threads::Threads)
endforeach()

enable_testing()
# Fixed targets must always pass under both ASan/UBSan and TSan.
add_test(NAME uaf_fixed COMMAND uaf_fixed)
add_test(NAME deadlock_fixed COMMAND deadlock_fixed)
add_test(NAME dangling_callback_fixed COMMAND dangling_callback_fixed)
# Buggy targets exit 0 cleanly when invoked without --trigger.
add_test(NAME uaf_target_usage COMMAND uaf_target)
add_test(NAME deadlock_target_usage COMMAND deadlock_target)
add_test(NAME dangling_callback_target_usage COMMAND dangling_callback_target)
