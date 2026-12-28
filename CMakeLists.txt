cmake_minimum_required(VERSION 3.12)
project(prng30 VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(BUILD_EXAMPLES   "Build example program"              ON)
option(BUILD_VISUALIZER "Build animated terminal visualizer" ON)
option(BUILD_BENCH      "Build benchmark/dump programs"      ON)

include(CheckCCompilerFlag)
check_c_compiler_flag(-mpopcnt PRNG30_HAS_POPCNT)

set(WARN_FLAGS
    -Wall -Wextra -Wpedantic
    -Wstrict-prototypes -Wmissing-prototypes
    -Wshadow -Wconversion -Wdouble-promotion
    -fno-strict-aliasing
)

add_library(prng30 src/prng.c)
set_target_properties(prng30 PROPERTIES
    PUBLIC_HEADER include/prng30.h
)
target_include_directories(prng30 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_options(prng30 PRIVATE ${WARN_FLAGS})

if(BUILD_EXAMPLES)
    add_executable(example examples/example.c)
    target_link_libraries(example PRIVATE prng30)
    target_compile_options(example PRIVATE ${WARN_FLAGS})
endif()

if(BUILD_VISUALIZER)
    add_executable(prng30_visualizer visualizer/visualizer.c)
    target_link_libraries(prng30_visualizer PRIVATE prng30)
    target_compile_options(prng30_visualizer PRIVATE ${WARN_FLAGS})
endif()

add_executable(tests
    tests/main.c
    tests/test_core.c
    tests/test_statistical.c
    tests/test_double.c
)
target_link_libraries(tests PRIVATE prng30 m)
target_compile_options(tests PRIVATE ${WARN_FLAGS})

enable_testing()
add_test(NAME prng30_tests COMMAND tests)

if(BUILD_BENCH)
    add_library(prng30_packed STATIC bench/packed_prng30.c)
    target_include_directories(prng30_packed PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/bench)
    target_compile_options(prng30_packed PRIVATE ${WARN_FLAGS})
    if(PRNG30_HAS_POPCNT)
        target_compile_options(prng30_packed PRIVATE -mpopcnt)
    endif()

    add_executable(packed_dump bench/packed_dump.c)
    target_link_libraries(packed_dump PRIVATE prng30_packed)
    target_compile_options(packed_dump PRIVATE ${WARN_FLAGS})

    add_executable(packed_check bench/packed_check.c)
    target_link_libraries(packed_check PRIVATE prng30 prng30_packed)
    target_compile_options(packed_check PRIVATE ${WARN_FLAGS})
    add_test(NAME prng30_packed_check COMMAND packed_check)

    add_executable(state_cycle bench/state_cycle.c)
    target_compile_options(state_cycle PRIVATE ${WARN_FLAGS})

    add_executable(practrand_dump bench/practrand_dump.c)
    target_link_libraries(practrand_dump PRIVATE prng30)
    target_compile_options(practrand_dump PRIVATE ${WARN_FLAGS})

    add_executable(nist_dump bench/nist_dump.c)
    target_link_libraries(nist_dump PRIVATE prng30)
    target_compile_options(nist_dump PRIVATE ${WARN_FLAGS})

    find_library(TESTU01_LIB  testu01)
    find_library(PROBDIST_LIB probdist)
    find_library(MYLIB_LIB    mylib)

    if(TESTU01_LIB AND PROBDIST_LIB AND MYLIB_LIB)
        add_executable(testu01_harness bench/testu01_harness.c)
        target_include_directories(testu01_harness PRIVATE /usr/include/testu01)
        target_link_libraries(testu01_harness PRIVATE prng30
            ${TESTU01_LIB} ${PROBDIST_LIB} ${MYLIB_LIB} m)
        target_compile_options(testu01_harness PRIVATE ${WARN_FLAGS})
    endif()
endif()

